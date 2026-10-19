/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * See http://www.apache.org/licenses/LICENSE-2.0.
 */
// Module purpose: carry an address, byte-inclusive candidate length, string datatype,
// and definition status from the matcher to StringsAnalyzer. String extraction uses
// the original encoding width and excludes only the sequence's trailing zero unit.
export module analyzers_new.FoundString;
import std;
import analyzers_new.model;
import analyzers_new.StringDataTypes;

export namespace ghidra::program::util::string {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::mem;

/// Identified candidate string whose length counts bytes, including a terminator.
class FoundString final {
    /// First byte of the source candidate.
    AddressPtr address_;
    /// Inclusive candidate byte count, including encoded terminator bytes.
    std::int32_t length_;
    /// Built-in encoding type selected by the active width matcher.
    DataTypePtr dataType_;
public:
    /// Retain matcher output without normalizing its exact byte extent.
    /// @param address Candidate first byte; it must be nonnull.
    /// @param length Positive byte count including any terminator.
    /// @param dataType Encoding datatype identity emitted by the matcher.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/FoundString.java
    FoundString(AddressPtr address, std::int32_t length, DataTypePtr dataType)
        : address_(std::move(address)), length_(length), dataType_(std::move(dataType)) {
        if (!address_ || !dataType_ || length_ <= 0)
            throw std::invalid_argument("FoundString requires an address, datatype, and positive length");
    }

    /// Read source byte length, including encoded terminator bytes.
    /// @return Inclusive sequence extent measured in bytes.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/FoundString.java
    std::int32_t getLength() const { return length_; }

    /// Read the candidate's first address identity.
    /// @return Shared address at the beginning of the sequence.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/FoundString.java
    AddressPtr getAddress() const { return address_; }

    /// Calculate the source inclusive last byte with address-space overflow checking.
    /// @return Address at start + byte length - 1.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/FoundString.java
    AddressPtr getEndAddress() const { return address_->add(static_cast<std::int64_t>(length_) - 1); }

    /// Read the retained source string datatype.
    /// @return Shared built-in encoding type.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/FoundString.java
    DataTypePtr getDataType() const { return dataType_; }

    /// Decode the sequence's accepted ASCII-compatible code units from memory.
    /// @param memory Memory supplying every candidate byte; access failures propagate.
    /// @return UTF-8 text with a final all-zero code unit omitted.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/string/FoundString.java (getString)
    std::string getString(Memory& memory) const {
        auto stringType = std::dynamic_pointer_cast<AbstractStringDataType>(dataType_);
        if (!stringType) throw std::logic_error("FoundString datatype is not a built-in string type");
        const auto width = stringType->getCharacterWidth();
        const auto units = static_cast<std::size_t>(length_) / static_cast<std::size_t>(width);
        std::string value;
        value.reserve(units);
        for (std::size_t unit = 0; unit < units; ++unit) {
            std::uint32_t character = 0;
            for (std::int32_t byteIndex = 0; byteIndex < width; ++byteIndex) {
                const auto byteAddress = address_->add(static_cast<std::int64_t>(unit * width + byteIndex));
                const auto byte = static_cast<std::uint8_t>(memory.getByte(byteAddress));
                const auto shift = memory.isBigEndian() ? (width - byteIndex - 1) * 8 : byteIndex * 8;
                character |= static_cast<std::uint32_t>(byte) << shift;
            }
            if (character == 0 && unit + 1 == units) break;
            // All matcher-accepted code units are ASCII; retain that contract rather than
            // silently inventing a replacement for an inconsistent runtime datatype.
            if (character > 0x7f) throw std::logic_error("String matcher produced a non-ASCII code unit");
            value.push_back(static_cast<char>(character));
        }
        return value;
    }
};
}
