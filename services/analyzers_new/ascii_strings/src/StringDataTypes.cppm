/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * See http://www.apache.org/licenses/LICENSE-2.0.
 */
// Module purpose: provide the built-in fixed ASCII/UTF-16/UTF-32 types and the
// terminated-C-string type selected by Ghidra's string command. Dynamic terminated
// extent discovery is bounded by the caller's memory-block remainder so a missing
// terminator cannot claim bytes from a neighboring block.
export module analyzers_new.StringDataTypes;
import std;
import analyzers_new.model;

export namespace ghidra::program::model::data {

/// Base for dynamically sized string types produced by the byte-stream matcher.
/// Each derived singleton records its encoding width and exact built-in type identity.
class AbstractStringDataType : public DataType {
    /// Original display and datatype name, retained for listings and diagnostics.
    std::string name_;
    /// Bytes per character for the source encoding.
    std::int32_t characterWidth_;
    /// Whether a nonpositive dynamic length request must scan for a zero code unit.
    bool nullTerminated_;

    /// Apply the source Dynamic length contract through a bounded byte reader.
    /// @tparam ReadByte Callable returning one signed source byte at an integer displacement.
    /// @param readByte Reader backed by the source MemBuffer or Program Memory.
    /// @param bigEndian Whether code-unit bytes use the Program's big-endian order.
    /// @param maxLength Maximum readable bytes, bounded by the containing memory block.
    /// @return Fixed extent for nonterminated types, terminated byte extent including zero, or -1 if absent.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractStringDataType.java (getLength(MemBuffer,int))
    template<class ReadByte>
    std::int32_t getLengthBounded(ReadByte&& readByte, bool bigEndian, std::int32_t maxLength) const {
        if (!nullTerminated_) return maxLength;
        if (maxLength <= 0) return -1;
        const auto completeLength = maxLength - (maxLength % characterWidth_);
        for (std::int32_t offset = 0; offset < completeLength; offset += characterWidth_) {
            std::uint32_t character = 0;
            for (std::int32_t byte = 0; byte < characterWidth_; ++byte) {
                const auto part = static_cast<std::uint8_t>(readByte(offset + byte));
                const auto shift = bigEndian ? (characterWidth_ - byte - 1) * 8 : byte * 8;
                character |= static_cast<std::uint32_t>(part) << shift;
            }
            // The source DataType extent includes the full zero code unit.
            if (character == 0) return offset + characterWidth_;
        }
        return -1;
    }
public:
    /// Retain the original type name and encoding width.
    /// @param name Ghidra built-in type name.
    /// @param characterWidth Number of bytes per character, restricted to 1, 2, or 4.
    /// @param nullTerminated Whether a nonpositive dynamic length must scan a terminator.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractStringDataType.java
    AbstractStringDataType(std::string name, std::int32_t characterWidth, bool nullTerminated = false)
        : name_(std::move(name)), characterWidth_(characterWidth), nullTerminated_(nullTerminated) {
        if (characterWidth_ != 1 && characterWidth_ != 2 && characterWidth_ != 4)
            throw std::invalid_argument("Unsupported string character width");
    }

    /// Preserve dynamic-length storage and source runtime-class type identity.
    /// @return -1, the original unsized Dynamic datatype length.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractStringDataType.java
    std::int32_t getLength() const override { return -1; }

    /// Resolve a dynamic string extent through the original source MemBuffer contract.
    /// @param buffer Memory buffer positioned at the string's first byte.
    /// @param maxLength Maximum byte extent supplied by the containing memory block.
    /// @return Fixed requested length or terminated byte length including its zero code unit; -1 if unterminated.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractStringDataType.java (getLength(MemBuffer,int))
    std::int32_t getLength(mem::MemBuffer& buffer, std::int32_t maxLength) const {
        return getLengthBounded([&buffer](int offset) { return buffer.getByte(offset); },
            buffer.isBigEndian(), maxLength);
    }

    /// Resolve a dynamic string extent directly from Program Memory for native DataUtilities callers.
    /// @param memory Program memory providing initialized bytes.
    /// @param address Candidate string start within the containing block.
    /// @param maxLength Additional caller byte limit; the method clamps it to the containing block end.
    /// @return Fixed requested length or terminated byte length including its zero code unit; -1 if absent in the bound.
    /// Original behavior: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractStringDataType.java (getLength(MemBuffer,int)); Memory/address overload is the native bounded adapter.
    std::int32_t getLength(mem::Memory& memory, const address::AddressPtr& address,
        std::int32_t maxLength) const {
        if (!address) throw std::invalid_argument("String length requires a nonnull start address");
        if (!nullTerminated_) return maxLength;
        const auto block = memory.getBlock(address);
        if (!block || !block->contains(address)) return -1;
        const auto offsetWithinBlock = address->getOffset() - block->getStart()->getOffset();
        const auto bytesRemaining = block->getSize() - offsetWithinBlock;
        if (bytesRemaining <= 0 || maxLength <= 0) return -1;
        const auto boundedLength = static_cast<std::int32_t>(std::min<std::int64_t>(
            bytesRemaining, std::min<std::int64_t>(maxLength, std::numeric_limits<std::int32_t>::max())));
        return getLengthBounded([&memory, &address](int offset) {
            return memory.getByte(address->add(offset));
        }, memory.isBigEndian(), boundedLength);
    }

    /// Expose the original datatype name used by the built-in manager.
    /// @return `string`, `unicode`, `unicode32`, or `TerminatedCString`.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractStringDataType.java
    std::string getName() const override { return name_; }

    /// Expose the original display name without deriving it from the encoding.
    /// @return Exact built-in display identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractStringDataType.java
    std::string getDisplayName() const override { return name_; }
    /// Return the common Ghidra string-label prefix before a value-specific label is composed.
    /// @return Source abbreviation used for data references to string values.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractStringDataType.java
    std::optional<std::string> getDefaultLabelPrefix() const override { return "s"; }

    /// Compare source built-in types by concrete class, not merely equal widths.
    /// @param dataType Candidate type, possibly null.
    /// @return True only when both types are the same Ghidra built-in class.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractStringDataType.java
    bool isEquivalent(const DataTypePtr& dataType) const override {
        return dataType != nullptr && typeid(*this) == typeid(*dataType);
    }

    /// Decode the source fixed-length string value used by listing/entity exports.
    /// @param buffer Program memory buffer positioned at the data start.
    /// @param settings Source data-instance settings; current built-ins use no analyzer-specific settings.
    /// @param length Actual listing byte extent, including the matcher terminator when present.
    /// @return UTF-8 text after the source fixed-string trailing-NUL trim.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractStringDataType.java (getValue)
    DataTypeValue getValue(mem::MemBuffer& buffer, const ghidra::docking::settings::Settings& settings,
        std::int32_t length) const override {
        (void)settings;
        if (length < 0 || length % characterWidth_ != 0)
            throw std::invalid_argument("String data length is not a complete character sequence");
        std::vector<std::uint32_t> units;
        units.reserve(static_cast<std::size_t>(length / characterWidth_));
        for (std::int32_t offset = 0; offset < length; offset += characterWidth_) {
            std::uint32_t value = 0;
            for (std::int32_t byte = 0; byte < characterWidth_; ++byte) {
                const auto part = static_cast<std::uint8_t>(buffer.getByte(offset + byte));
                const auto shift = buffer.isBigEndian()
                    ? (characterWidth_ - byte - 1) * 8 : byte * 8;
                value |= static_cast<std::uint32_t>(part) << shift;
            }
            units.push_back(value);
        }
        // Fixed-length Ghidra strings trim every trailing NUL code unit, but keep interior NULs.
        while (!units.empty() && units.back() == 0) units.pop_back();
        std::string result;
        for (auto value : units) {
            if (value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff))
                throw std::logic_error("String datatype contains an invalid Unicode code point");
            if (value <= 0x7f) result.push_back(static_cast<char>(value));
            else if (value <= 0x7ff) {
                result.push_back(static_cast<char>(0xc0 | (value >> 6)));
                result.push_back(static_cast<char>(0x80 | (value & 0x3f)));
            }
            else if (value <= 0xffff) {
                result.push_back(static_cast<char>(0xe0 | (value >> 12)));
                result.push_back(static_cast<char>(0x80 | ((value >> 6) & 0x3f)));
                result.push_back(static_cast<char>(0x80 | (value & 0x3f)));
            }
            else {
                result.push_back(static_cast<char>(0xf0 | (value >> 18)));
                result.push_back(static_cast<char>(0x80 | ((value >> 12) & 0x3f)));
                result.push_back(static_cast<char>(0x80 | ((value >> 6) & 0x3f)));
                result.push_back(static_cast<char>(0x80 | (value & 0x3f)));
            }
        }
        return result;
    }

    /// Expose encoding width to FoundString's source StringDataInstance mapping.
    /// @return One, two, or four bytes per encoded code unit.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractStringDataType.java
    std::int32_t getCharacterWidth() const { return characterWidth_; }
};

/// Fixed-length default-ASCII string datatype emitted by the UTF8 matcher.
class StringDataType final : public AbstractStringDataType {
public:
    /// Shared built-in identity retained by every single-byte sequence.
    static const std::shared_ptr<StringDataType> dataType;

    /// Construct the original `string` datatype identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/StringDataType.java
    StringDataType() : AbstractStringDataType("string", 1) {}
};

/// Fixed-length UTF-16 string datatype emitted by the two-byte matcher.
class UnicodeDataType final : public AbstractStringDataType {
public:
    /// Shared built-in identity retained by every UTF-16 sequence.
    static const std::shared_ptr<UnicodeDataType> dataType;

    /// Construct the original `unicode` datatype identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/UnicodeDataType.java
    UnicodeDataType() : AbstractStringDataType("unicode", 2) {}
};

/// Fixed-length UTF-32 string datatype emitted by the four-byte matcher.
class Unicode32DataType final : public AbstractStringDataType {
public:
    /// Shared built-in identity retained by every UTF-32 sequence.
    static const std::shared_ptr<Unicode32DataType> dataType;

    /// Construct the original `unicode32` datatype identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Unicode32DataType.java
    Unicode32DataType() : AbstractStringDataType("unicode32", 4) {}
};

/// Source Ghidra null-terminated single-byte C string datatype selected by CreateStringCmd.
class TerminatedStringDataType final : public AbstractStringDataType {
public:
    /// Shared built-in identity for source `TerminatedCString` values.
    static const std::shared_ptr<TerminatedStringDataType> dataType;

    /// Construct the null-terminated ASCII-compatible source datatype.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/TerminatedStringDataType.java
    TerminatedStringDataType() : AbstractStringDataType("TerminatedCString", 1, true) {}
};

/// Single shared instance matches Java's static built-in datatype singleton.
inline const std::shared_ptr<StringDataType> StringDataType::dataType = std::make_shared<StringDataType>();
/// Single shared instance matches Java's static built-in datatype singleton.
inline const std::shared_ptr<UnicodeDataType> UnicodeDataType::dataType = std::make_shared<UnicodeDataType>();
/// Single shared instance matches Java's static built-in datatype singleton.
inline const std::shared_ptr<Unicode32DataType> Unicode32DataType::dataType = std::make_shared<Unicode32DataType>();
/// Single shared instance matches Java's static built-in datatype singleton.
inline const std::shared_ptr<TerminatedStringDataType> TerminatedStringDataType::dataType = std::make_shared<TerminatedStringDataType>();
}
