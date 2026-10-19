/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: translate Ghidra's bulk fixed-length pattern finite-state
// matcher, including value-based state deduplication, ordered completed-pattern
// emission, iterator buffering, effective-mark filtering and triple-buffer stream
// processing. The dedup hash table is not iterated, so its native bucket layout
// cannot affect source state creation, transition traversal or emitted matches.
export module analyzers_new.byte_patterns:BulkPatternSearcher;
import std;
export import :BytePattern;
export import :Match;
export import :ExtendedByteSequence;
export import :InputStreamBufferByteSequence;
import analyzers_new.InputStream;
import analyzers_new.task;

export namespace ghidra::util::bytesearch {
/// Original state machine matcher; patterns remain shared mutable Java-like objects.
/// @tparam T Concrete BytePattern family implementing source equals/hashCode behavior.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
template<class T> class BulkPatternSearcher {
    /// Original default reusable stream buffer capacity.
    static constexpr std::int32_t DEFAULT_BUFFER_SIZE = 4096;
    /// Original pattern-list object; callers may retain and mutate the list identity.
    std::shared_ptr<std::vector<std::shared_ptr<T>>> patterns;

    /// One original matcher state, with completed lists and transitions computed breadth-first.
    struct SearchState {
        /// Active original pattern list, retaining source order and duplicates.
        std::vector<std::shared_ptr<T>> activePatterns;
        /// Null when no active pattern completes at this level.
        std::optional<std::vector<std::shared_ptr<T>>> completedPatterns;
        /// One original transition per unsigned byte value.
        std::array<std::shared_ptr<SearchState>, 256> nextStates{};
        /// Bytes matched on entering this state.
        std::int32_t level;
        /// Java Objects.hash(activePatterns, level), frozen at state construction.
        std::int32_t hash;

        /// Freeze source list hash and level when constructing a state.
        /// @param activePatterns Ordered pattern list.
        /// @param level Number of bytes already matched.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        SearchState(std::vector<std::shared_ptr<T>> activePatterns, std::int32_t level)
            : activePatterns(std::move(activePatterns)), level(level) {
            std::uint32_t listHash = 1;
            for (auto const& pattern : this->activePatterns) listHash = listHash * 31U + (pattern ? static_cast<std::uint32_t>(pattern->hashCode()) : 0U);
            hash = std::bit_cast<std::int32_t>((31U + listHash) * 31U + static_cast<std::uint32_t>(level));
        }

        /// Read the frozen Java state hash. @return Original signed hash bits.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        std::int32_t hashCode() const { return hash; }

        /// Compare original frozen hash, level and pattern-list value equality.
        /// @param obj Nullable other same-family state.
        /// @return Original equality result; equal pattern objects can deduplicate despite different actions.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        bool equals(SearchState const* obj) const {
            if (this == obj) return true;
            if (!obj) return false;
            if (hash != obj->hash) return false;
            if (level != obj->level || activePatterns.size() != obj->activePatterns.size()) return false;
            for (std::size_t i = 0; i < activePatterns.size(); ++i) {
                auto const& a = activePatterns[i];
                auto const& b = obj->activePatterns[i];
                if (!(a == b || (a && b && a->equals(b.get())))) return false;
            }
            return true;
        }

        /// Allocate the original zero-filled 256-entry transition array.
        /// @return Array of null transitions.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        std::array<std::shared_ptr<SearchState>, 256> createTransitionArray() { return {}; }

        /// Build the original completed list, returning Java null for an empty result.
        /// @return Ordered completed patterns or absent when no pattern ends here.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        std::optional<std::vector<std::shared_ptr<T>>> buildFullyMatchedPatternsList() {
            std::vector<std::shared_ptr<T>> list;
            for (auto const& pattern : activePatterns) if (pattern->getSize() == level) list.push_back(pattern);
            return list.empty() ? std::nullopt : std::optional<std::vector<std::shared_ptr<T>>>(std::move(list));
        }

        /// Filter active patterns for one transition byte while preserving list order.
        /// @param inputValue Unsigned candidate byte 0–255.
        /// @return Patterns matching at this state's original level.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        std::vector<std::shared_ptr<T>> getMatchingPatternsForTransitionValue(std::int32_t inputValue) {
            std::vector<std::shared_ptr<T>> matchedPatterns;
            for (auto const& pattern : activePatterns) if (pattern->isMatch(level, inputValue)) matchedPatterns.push_back(pattern);
            return matchedPatterns;
        }

        /// Emit every completed pattern to either an ArrayList or queue analogue.
        /// @param results Source collection abstraction supporting push_back.
        /// @param start Raw match-start offset.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        template<class Collection> void addMatches(Collection& results, std::int32_t start) {
            if (!completedPatterns) return;
            for (auto const& pattern : *completedPatterns) results.emplace_back(pattern, start, pattern->getSize());
        }

        /// Emit completed patterns whose official marks lie in the permitted main-buffer interval.
        /// @param results Match list receiving source-order results.
        /// @param start Raw pattern-start index, including negative lookbehind indexes.
        /// @param min Minimum accepted effective mark index.
        /// @param max Maximum accepted effective mark index inclusive.
        /// @param streamOffset Global offset of the main buffer.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        void addMatchesFilteredByEffectiveStart(std::vector<Match<T>>& results, std::int32_t start,
            std::int32_t min, std::int32_t max, std::int64_t streamOffset) {
            if (!completedPatterns) return;
            for (auto const& pattern : *completedPatterns) {
                auto actualStart = start + pattern->getPreSequenceLength();
                if (actualStart >= min && actualStart <= max) results.emplace_back(pattern, streamOffset + start, pattern->getSize());
            }
        }

        /// SearchState pointer hash adapter; cache bucket order is never traversed.
        struct StateHash {
            /// Hash a source state. @param value State object. @return Frozen hash bits.
            /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java (HashMap.get/put)
            std::size_t operator()(std::shared_ptr<SearchState> const& value) const { return static_cast<std::uint32_t>(value->hashCode()); }
        };
        /// SearchState pointer value-comparison adapter.
        struct StateEqual {
            /// Compare source states. @param a Lookup state. @param b Stored state. @return Source equals.
            /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java (HashMap.get/put)
            bool operator()(std::shared_ptr<SearchState> const& a, std::shared_ptr<SearchState> const& b) const { return a->equals(b.get()); }
        };
        /// Source HashMap semantic seam; no iteration is performed.
        using Cache = std::unordered_map<std::shared_ptr<SearchState>, std::shared_ptr<SearchState>, StateHash, StateEqual>;

        /// Get/reuse the first equal state before enqueuing a newly created state.
        /// @param patterns Candidate active-pattern list.
        /// @param cache Original value-deduplication map.
        /// @param unresolved Breadth-first construction queue.
        /// @return Existing equal state or newly inserted state.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        std::shared_ptr<SearchState> getSearchState(std::vector<std::shared_ptr<T>> patterns, Cache& cache,
            std::deque<std::shared_ptr<SearchState>>& unresolved) {
            auto newState = std::make_shared<SearchState>(std::move(patterns), level + 1);
            auto existing = cache.find(newState);
            if (existing != cache.end()) return existing->second;
            cache.emplace(newState, newState);
            unresolved.push_back(newState);
            return newState;
        }

        /// Compute completed patterns and byte transitions exactly in unsigned-byte order.
        /// @param unresolved Source breadth-first work queue.
        /// @param cache Shared state-deduplication map.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        void computeTransitions(std::deque<std::shared_ptr<SearchState>>& unresolved, Cache& cache) {
            completedPatterns = buildFullyMatchedPatternsList();
            nextStates = createTransitionArray();
            if (completedPatterns && completedPatterns->size() == activePatterns.size()) return;
            for (std::int32_t inputValue = 0; inputValue < 256; ++inputValue) {
                auto matchedPatterns = getMatchingPatternsForTransitionValue(inputValue);
                if (!matchedPatterns.empty()) nextStates[inputValue] = getSearchState(std::move(matchedPatterns), cache, unresolved);
            }
        }
    };

    /// Root state, intentionally excluded from the deduplication cache.
    std::shared_ptr<SearchState> startState;
    /// Effective stream-buffer capacity.
    std::int32_t bufferSize = DEFAULT_BUFFER_SIZE;
    /// Unique constructed states, including root.
    std::int32_t uniqueStateCount = 0;
    /// Longest full pattern byte count.
    std::int32_t maxPatternLength = 0;

    /// Compute source maximum pattern length before state construction.
    /// @return Largest getSize() value, or zero for an empty list.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    std::int32_t computeMaxPatternLength() {
        std::int32_t max = 0;
        for (auto const& pattern : *patterns) max = std::max(max, pattern->getSize());
        return max;
    }

    /// Build original states breadth-first with stable first-equal cache retention.
    /// @return Root state of the completed matcher.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    std::shared_ptr<SearchState> buildStateMachine() {
        std::deque<std::shared_ptr<SearchState>> unprocessed;
        typename SearchState::Cache dedupCache;
        auto start = std::make_shared<SearchState>(*patterns, 0);
        unprocessed.push_back(start);
        while (!unprocessed.empty()) {
            auto next = unprocessed.front();
            unprocessed.pop_front();
            next->computeTransitions(unprocessed, dedupCache);
        }
        uniqueStateCount = static_cast<std::int32_t>(dedupCache.size()) + 1;
        dedupCache.clear();
        return start;
    }

    /// Search an extended byte sequence with stream-relative output coordinates.
    /// @param bytes Main/pre/post byte view.
    /// @param results Original ordered match accumulator.
    /// @param streamOffset Main-buffer global offset.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    void search(ExtendedByteSequence const& bytes, std::vector<Match<T>>& results, std::int64_t streamOffset) {
        for (std::int32_t start = -bytes.getPreLength(); start < bytes.getLength(); ++start) {
            auto state = startState;
            for (std::int32_t j = start; j < bytes.getExtendedLength(); ++j) {
                auto index = static_cast<std::uint8_t>(bytes.getByte(j));
                auto nextState = state->nextStates[index];
                if (!nextState) break;
                nextState->addMatchesFilteredByEffectiveStart(results, start, 0, bytes.getLength() - 1, streamOffset);
                state = nextState;
            }
        }
    }

    /// Source InputStream wrapper preserving restricted/unrestricted read quirks.
    class RestrictedStream final : public java::io::InputStream {
        /// Maximum bytes for array reads; negative means unrestricted there only.
        std::int64_t maxRead;
        /// Total bytes actually returned so far.
        std::int64_t totalRead = 0;
        /// Borrowed source stream, alive for the whole search invocation.
        java::io::InputStream& inputStream;
    public:
        /// Bind original stream and restriction.
        /// @param inputStream Borrowed stream.
        /// @param maxRead Original maximum, including -1 unrestricted array reads.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        RestrictedStream(java::io::InputStream& inputStream, std::int64_t maxRead) : maxRead(maxRead), inputStream(inputStream) {}
        /// Delegate array read to original offset/count overload.
        /// @param buf Destination. @return Nonnegative source-normalized read count.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        std::int32_t read(std::span<std::int8_t> buf) override { return read(buf, 0, static_cast<std::int32_t>(buf.size())); }
        /// Apply restriction only when maxRead is nonnegative, and normalize EOF to zero.
        /// @param buf Destination. @param offset First destination index. @param amount Requested bytes.
        /// @return Nonnegative read count; underlying errors propagate.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        std::int32_t read(std::span<std::int8_t> buf, std::int32_t offset, std::int32_t amount) override {
            auto amountToRead = amount;
            if (maxRead >= 0) {
                auto remaining = maxRead - totalRead;
                amountToRead = static_cast<std::int32_t>(std::min<std::int64_t>(remaining, amount));
            }
            auto n = inputStream.read(buf, offset, amountToRead);
            n = n > 0 ? n : 0;
            totalRead += n;
            return n;
        }
        /// Preserve the source scalar-read guard, including its behavior for maxRead=-1.
        /// @return Unsigned byte or -1 for restriction/EOF.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        std::int32_t read() override {
            if (totalRead >= maxRead) return -1;
            auto value = inputStream.read();
            if (value < 0) return -1;
            ++totalRead;
            return value;
        }
    };

public:
    /// Construct the matcher from the original pattern-list object.
    /// @param patterns Shared list preserving Java list identity and mutation visibility.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    explicit BulkPatternSearcher(std::shared_ptr<std::vector<std::shared_ptr<T>>> patterns) : patterns(std::move(patterns)) {
        if (!this->patterns) throw std::invalid_argument("Null bulk pattern list");
        maxPatternLength = computeMaxPatternLength();
        startState = buildStateMachine();
    }
    /// Native ownership bridge for a locally constructed source list.
    /// @param patterns Source ordered patterns copied as shared handles into an owned list.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java (Java list lifetime mapping)
    explicit BulkPatternSearcher(std::vector<std::shared_ptr<T>> const& patterns)
        : BulkPatternSearcher(std::make_shared<std::vector<std::shared_ptr<T>>>(patterns)) {}

    /// Original lazy byte-array iterator; it buffers all matches for one start before advancing.
    class ByteArrayMatchIterator {
        /// Borrowed Java byte-array identity retained through a shared vector handle.
        std::shared_ptr<std::vector<std::int8_t>> bytes;
        /// Upper search bound clamped to allocated array length.
        std::int32_t length;
        /// Next raw pattern-start index.
        std::int32_t patternStart = 0;
        /// Original FIFO result buffer.
        std::deque<Match<T>> resultBuffer;
        /// State-machine root retained after the outer matcher is released.
        std::shared_ptr<SearchState> root;

        /// Advance by starts until at least one result is buffered or input is exhausted.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        void findNext() {
            while (patternStart < length && resultBuffer.empty()) {
                auto state = root;
                for (std::int32_t i = patternStart; i < length; ++i) {
                    auto index = static_cast<std::uint8_t>(bytes->at(i));
                    state = state->nextStates[index];
                    if (!state) break;
                    state->addMatches(resultBuffer, patternStart);
                }
                ++patternStart;
            }
        }
    public:
        /// Original whole-array constructor plus explicit outer state binding.
        /// @param input Shared original byte array. @param root Matcher root replacing Java outer capture.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        ByteArrayMatchIterator(std::shared_ptr<std::vector<std::int8_t>> input, std::shared_ptr<SearchState> root)
            : ByteArrayMatchIterator(input, static_cast<std::int32_t>(input->size()), std::move(root)) {}
        /// Original explicit-length constructor plus outer-state binding.
        /// @param input Shared Java-array analogue. @param length Requested valid prefix. @param root Matcher root.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        ByteArrayMatchIterator(std::shared_ptr<std::vector<std::int8_t>> input, std::int32_t length, std::shared_ptr<SearchState> root)
            : bytes(std::move(input)), length(std::min(length, static_cast<std::int32_t>(bytes->size()))), root(std::move(root)) { findNext(); }
        /// Test buffered matches. @return True when next() can return a match.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        bool hasNext() const { return !resultBuffer.empty(); }
        /// Poll original FIFO and refill after consuming the last buffered result.
        /// @return Nullable match, preserving Java Queue.poll at exhaustion.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
        std::optional<Match<T>> next() {
            std::optional<Match<T>> nextResult;
            if (!resultBuffer.empty()) { nextResult = resultBuffer.front(); resultBuffer.pop_front(); }
            if (resultBuffer.empty()) findNext();
            return nextResult;
        }
    };

    /// Search an entire source byte array lazily.
    /// @param input Shared mutable Java-array analogue.
    /// @return Original buffered iterator retaining input/root lifetimes.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    ByteArrayMatchIterator search(std::shared_ptr<std::vector<std::int8_t>> input) { return ByteArrayMatchIterator(std::move(input), startState); }
    /// Search a clamped valid prefix lazily.
    /// @param input Shared source byte array. @param length Actual valid prefix length.
    /// @return Original buffered iterator.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    ByteArrayMatchIterator search(std::shared_ptr<std::vector<std::int8_t>> input, std::int32_t length) { return ByteArrayMatchIterator(std::move(input), length, startState); }
    /// Append matches for an entire byte array.
    /// @param input Source bytes. @param results Original ordered output accumulator.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    void search(std::span<std::int8_t const> input, std::vector<Match<T>>& results) { search(input, static_cast<std::int32_t>(input.size()), results); }
    /// Append every raw match in start/length/pattern source order.
    /// @param input Byte-array storage. @param numBytes Actual searchable prefix. @param results Match accumulator.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    void search(std::span<std::int8_t const> input, std::int32_t numBytes, std::vector<Match<T>>& results) {
        for (std::int32_t patternStart = 0; patternStart < numBytes; ++patternStart) {
            auto state = startState;
            for (std::int32_t i = patternStart; i < numBytes; ++i) {
                if (i < 0 || static_cast<std::size_t>(i) >= input.size()) throw std::out_of_range("Bulk pattern byte-array bounds");
                auto index = static_cast<std::uint8_t>(input[i]);
                auto nextState = state->nextStates[index];
                if (!nextState) break;
                nextState->addMatches(results, patternStart);
                state = nextState;
            }
        }
    }
    /// Append only matches beginning at the array's first byte.
    /// @param input Source byte-array storage. @param numBytes Valid prefix. @param results Match accumulator.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    void matches(std::span<std::int8_t const> input, std::int32_t numBytes, std::vector<Match<T>>& results) {
        auto state = startState;
        for (std::int32_t i = 0; i < numBytes; ++i) {
            if (i < 0 || static_cast<std::size_t>(i) >= input.size()) throw std::out_of_range("Bulk pattern byte-array bounds");
            auto index = static_cast<std::uint8_t>(input[i]);
            auto nextState = state->nextStates[index];
            if (!nextState) break;
            nextState->addMatches(results, 0);
            state = nextState;
        }
    }
    /// Search an extended view at global stream offset zero.
    /// @param bytes Main/pre/post view. @param results Ordered match accumulator.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    void search(ExtendedByteSequence const& bytes, std::vector<Match<T>>& results) { search(bytes, results, 0); }
    /// Search an unrestricted input stream with the original -1 maximum sentinel.
    /// @param inputStream Borrowed stream. @param results Ordered accumulator. @param monitor Progress/cancellation sink.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    void search(java::io::InputStream& inputStream, std::vector<Match<T>>& results, ghidra::util::task::TaskMonitor& monitor) { search(inputStream, -1, results, monitor); }
    /// Search a restricted stream using the exact original three-buffer rotation.
    /// @param inputStream Borrowed stream with original partial-read semantics.
    /// @param maxRead Maximum raw bytes whose main-buffer marks may match; negative means unrestricted.
    /// @param results Ordered match accumulator.
    /// @param monitor Original progress/cancellation monitor.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    void search(java::io::InputStream& inputStream, std::int64_t maxRead, std::vector<Match<T>>& results,
        ghidra::util::task::TaskMonitor& monitor) {
        RestrictedStream restrictedStream(inputStream, maxRead);
        auto bufSize = std::max(maxPatternLength, bufferSize);
        std::int64_t streamOffset = 0;
        auto pre = std::make_shared<InputStreamBufferByteSequence>(bufSize);
        auto main = std::make_shared<InputStreamBufferByteSequence>(bufSize);
        auto post = std::make_shared<InputStreamBufferByteSequence>(bufSize);
        main->load(restrictedStream, bufSize);
        post->load(restrictedStream, bufSize);
        while (main->getLength() > 0 && post->getLength() > 0) {
            if (monitor.isCancelled()) return;
            ExtendedByteSequence combined(main, pre, post, maxPatternLength);
            search(combined, results, streamOffset);
            monitor.incrementProgress(main->getLength());
            streamOffset += main->getLength();
            auto tmp = pre;
            pre = main;
            main = post;
            post = tmp;
            post->load(restrictedStream, bufSize);
        }
        post->load(inputStream, maxPatternLength);
        ExtendedByteSequence combined(main, pre, post, maxPatternLength);
        search(combined, results, streamOffset);
        monitor.incrementProgress(main->getLength());
    }
    /// Override stream buffer size exactly as the original testing API permits.
    /// @param bufferSize New effective capacity; original source performs no validation here.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    void setBufferSize(std::int32_t bufferSize) { this->bufferSize = bufferSize; }
    /// Read longest full pattern length. @return Source-computed maximum.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    std::int32_t getMaxPatternLength() const { return maxPatternLength; }
    /// Read unique state count. @return Deduplicated states including root.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    std::int32_t getUniqueStateCount() const { return uniqueStateCount; }
};
}
