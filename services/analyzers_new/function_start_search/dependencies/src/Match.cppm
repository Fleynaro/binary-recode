/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve the original pattern match value, including source
// array-relative starts, concrete-class equality, Java hash wrapping and retained
// pattern identity/value equality. AddressMatch extends it in a separate file.
export module analyzers_new.byte_patterns:Match;
import std;
export import :BytePattern;

export namespace ghidra::util::bytesearch {
/// Original match descriptor; a shared pattern handle preserves Java ownership.
/// @tparam T Original concrete byte-pattern family.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Match.java
template<class T> class Match {
    /// Pattern object that matched; null remains representable as in the Java constructor.
    std::shared_ptr<T> pattern;
    /// Raw pattern start relative to its searched stream/buffer.
    std::int64_t start;
    /// Full pattern byte length.
    std::int32_t length;
public:
    /// Retain an original pattern match descriptor without normalizing offsets.
    /// @param pattern Pattern object that matched.
    /// @param start Raw buffer/stream offset.
    /// @param length Full matched byte count.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Match.java
    Match(std::shared_ptr<T> pattern, std::int64_t start, std::int32_t length)
        : pattern(std::move(pattern)), start(start), length(length) {}
    /// Support Java getClass-sensitive derived match equality through native RTTI.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Match.java (native polymorphic mapping)
    virtual ~Match() = default;
    /// Read matched byte length. @return Full pattern size.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Match.java
    std::int32_t getLength() const { return length; }
    /// Read raw start offset. @return Original buffer/stream start, possibly negative for lookbehind.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Match.java
    std::int64_t getStart() const { return start; }
    /// Retain matched pattern identity. @return Original shared pattern object.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Match.java
    std::shared_ptr<T> getPattern() const { return pattern; }
    /// Render the original raw match diagnostic. @return Pattern text followed by decimal offset.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Match.java
    virtual std::string toString() const { return pattern->toString() + " @ " + std::to_string(start); }

    /// Apply Objects.hash(pattern,start,length) with signed Java-int result bits.
    /// @return Original combined hash.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Match.java
    virtual std::int32_t hashCode() const {
        auto longBits = static_cast<std::uint64_t>(start);
        std::uint32_t hash = 1;
        hash = hash * 31U + (pattern ? static_cast<std::uint32_t>(pattern->hashCode()) : 0U);
        hash = hash * 31U + static_cast<std::uint32_t>(longBits ^ (longBits >> 32));
        hash = hash * 31U + static_cast<std::uint32_t>(length);
        return std::bit_cast<std::int32_t>(hash);
    }

    /// Compare concrete class, original pattern value and both match coordinates.
    /// @param obj Nullable other match object.
    /// @return Java equals result, including exact derived-class exclusion.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Match.java
    virtual bool equals(Match const* obj) const {
        if (this == obj) return true;
        if (!obj) return false;
        if (typeid(*this) != typeid(*obj)) return false;
        auto patternsEqual = pattern == obj->pattern || (pattern && obj->pattern && pattern->equals(obj->pattern.get()));
        return patternsEqual && start == obj->start && length == obj->length;
    }
};
}
