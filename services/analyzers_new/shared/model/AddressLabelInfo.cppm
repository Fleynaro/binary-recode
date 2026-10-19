/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain processor-language default labels with their source
// inclusive byte extent, nullable metadata and entry/code-pointer classifications.
// This record does not create symbols; importer/runtime and EntryPointAnalyzer
// consume the retained metadata in the original source order.
export module analyzers_new.model:AddressLabelInfo;
import std;
export import :Address;
export import :ProcessorSymbolType;
import analyzers_new.task;
import analyzers_new.JavaCharacter;
export namespace ghidra::program::model::lang {
/// Retained language-owned default label; addresses share source identities and metadata is immutable.
class AddressLabelInfo {
    /// Original starting address.
    address::AddressPtr address_;
    /// Inclusive final byte, validated at construction.
    address::AddressPtr end_;
    /// Nonempty validated UTF-8 label spelling.
    std::string label_;
    /// Nullable source description.
    std::optional<std::string> description_;
    /// Requested primary symbol status.
    bool primary_;
    /// Processor-declared analysis entry status.
    bool entry_;
    /// Nullable source CODE/CODE_PTR discriminator.
    std::optional<util::ProcessorSymbolType> type_;
    /// Positive byte extent, defaulting to the addressable unit.
    int size_;
    /// Nullable explicit volatility override.
    std::optional<bool> volatile_;
public:
    /// Retain validated processor-default metadata and calculate its no-wrap inclusive extent.
    /// @param address Non-null source start. @param size Optional byte size; absent/nonpositive defaults to address unit.
    /// @param label Non-null/nonempty source name. @param description Nullable descriptive text.
    /// @param primary Whether requested primary. @param entry Whether analysis entry.
    /// @param type Nullable processor classification. @param volatileValue Nullable volatility override.
    /// @throws InvalidInputException For malformed labels; AddressOverflowException for extent overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (<init>)
    AddressLabelInfo(address::AddressPtr address, std::optional<int> size, std::string label,
        std::optional<std::string> description, bool primary, bool entry,
        std::optional<util::ProcessorSymbolType> type, std::optional<bool> volatileValue)
        : address_(std::move(address)), label_(std::move(label)), description_(std::move(description)),
          primary_(primary), entry_(entry), type_(type), size_(0), volatile_(volatileValue) {
        if (!address_) throw std::invalid_argument("Processor label requires an address");
        const auto units = java::lang::Character::utf16(label_);
        if (units.empty()) throw ghidra::util::exception::InvalidInputException(std::string("Symbol name can't be empty string"));
        if (units.size() > 2000) throw ghidra::util::exception::InvalidInputException(std::string("Symbol name exceeds maximum length of 2000"));
        for (const char16_t c : units) {
            // SymbolUtilities rejects Unicode separators and controls; supplementary separator/control code points
            // do not exist in the Java categories used by this source check.
            const bool space = java::lang::Character::isWhitespace(c) || c == 0xa0 || c == 0x2007 || c == 0x202f;
            if (c <= 0x1f || (c >= 0x7f && c <= 0x9f) || space)
                throw ghidra::util::exception::InvalidInputException(std::string("Symbol name contains invalid characters"));
        }
        size_ = !size || *size <= 0 ? address_->getAddressSpace().getAddressableUnitSize() : *size;
        end_ = address_->addNoWrap(size_ - 1);
    }
    /// Read original address identity. @return Non-null retained start.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (getAddress)
    address::AddressPtr getAddress() const { return address_; }
    /// Read inclusive extent. @return Validated retained end.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (getEndAddress)
    address::AddressPtr getEndAddress() const { return end_; }
    /// Read source label. @return Validated retained spelling.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (getLabel)
    std::string getLabel() const { return label_; }
    /// Read nullable description. @return Null remains distinct from an empty string.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (getDescription)
    std::optional<std::string> getDescription() const { return description_; }
    /// Read source byte extent. @return Positive construction-time extent.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (getByteSize)
    int getByteSize() const { return size_; }
    /// Read source primary flag. @return Requested label precedence.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (isPrimary)
    bool isPrimary() const { return primary_; }
    /// Read nullable volatility. @return Null means no processor override.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (isVolatile)
    std::optional<bool> isVolatile() const { return volatile_; }
    /// Read source processor discriminator. @return Optional CODE/CODE_PTR.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (getProcessorSymbolType)
    std::optional<util::ProcessorSymbolType> getProcessorSymbolType() const { return type_; }
    /// Read original entry flag. @return True only for declared entries.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (isEntry)
    bool isEntry() const { return entry_; }
    /// Compare original textual addresses then label UTF-16 units, not numeric addresses.
    /// @param other Nullable source peer. @return Java-style signed ordering.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (compareTo)
    int compareTo(const AddressLabelInfo* other) const {
        if (!other) return 1;
        const auto a = java::lang::Character::utf16(address_->toString());
        const auto b = java::lang::Character::utf16(other->address_->toString());
        if (a != b) return a < b ? -1 : 1;
        const auto left = java::lang::Character::utf16(label_);
        const auto right = java::lang::Character::utf16(other->label_);
        return left == right ? 0 : left < right ? -1 : 1;
    }
    /// Render source diagnostic fields with nullable processor/description metadata.
    /// @return Original field-order string, excluding no fields.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/AddressLabelInfo.java (toString)
    std::string toString() const {
        const auto type = !type_ ? "null" : *type_ == util::ProcessorSymbolType::CODE ? "CODE" : "CODE_PTR";
        return "LABEL INFO NAME=" + label_ + ", ADDR=" + address_->toString() + ", isEntry = " +
            (entry_ ? "true" : "false") + ", type = " + type + (description_ ? "description = " + *description_ : "");
    }
};
}
