/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: transfer pointer construction, source name/display, storage width
// and ordinary-space unsigned value decoding required by the analyzer closure.
// Source BuiltIn ancestry, conflict-path recursive equivalence, typedef settings and
// segmented pointers remain explicitly pending; unsupported cases fail rather than
// reporting falsely equivalent types or fabricated targets.
export module analyzers_new.model:PointerDataType;
import std;
export import :Pointer;
export import :DataTypeManager;
export import :MemBuffer;
export import :AddressOutOfBoundsException;
export import :MutabilitySettingsDefinition;

export namespace ghidra::program::model::data {
/// Source pointer type subset; manager identity is borrowed, target type is retained.
class PointerDataType : public Pointer {
    /// Nullable referenced type; null is the source untyped pointer.
    DataTypePtr referencedDataType_;
    /// Source explicit pointer width, normalized to -1 for dynamic width.
    int length_;
    /// Borrowed source manager; null uses original default four-byte organization.
    DataTypeManager* dataMgr_;
    /// Lazily cached original display name; source refresh notifications are pending.
    mutable std::optional<std::string> displayName_;
    /// Construct original unique stored name. @param referencedDataType Nullable target type. @param ptrLength Original constructor width before normalization. @return Source name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    static std::string constructUniqueName(const DataTypePtr& referencedDataType, int ptrLength) {
        std::string s = referencedDataType ? referencedDataType->getName() + " *" : "pointer";
        if (ptrLength > 0) s += std::to_string(std::bit_cast<std::int32_t>(8U * std::uint32_t(ptrLength)));
        return s;
    }
public:
    /// Original maximum ordinary stored pointer bytes.
    static constexpr int MAX_POINTER_SIZE_BYTES = 8;
    /// Original default pointer type name.
    static constexpr std::string_view POINTER_NAME = "pointer";
    /// Original globally shared dynamically sized untyped pointer.
    static const std::shared_ptr<PointerDataType> dataType;
    /// Construct source untyped dynamic default pointer.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    PointerDataType() : PointerDataType(nullptr, -1, nullptr) {}
    /// Construct source manager-sized untyped pointer. @param dtm Borrowed manager.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    explicit PointerDataType(DataTypeManager& dtm) : PointerDataType(nullptr, -1, &dtm) {}
    /// Construct source dynamic typed pointer. @param referencedDataType Nullable target.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    explicit PointerDataType(DataTypePtr referencedDataType) : PointerDataType(std::move(referencedDataType), -1, nullptr) {}
    /// Construct source explicit-width pointer. @param referencedDataType Nullable target. @param length Width, nonpositive means dynamic.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    PointerDataType(DataTypePtr referencedDataType, int length) : PointerDataType(std::move(referencedDataType), length, nullptr) {}
    /// Construct source manager-sized typed pointer. @param referencedDataType Nullable target. @param dtm Borrowed manager.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    PointerDataType(DataTypePtr referencedDataType, DataTypeManager& dtm) : PointerDataType(std::move(referencedDataType), -1, &dtm) {}
    /// Construct source explicit/manager-sized pointer. @param referencedDataType Nullable target. @param length Explicit width or nonpositive dynamic sentinel. @param dtm Borrowed manager.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    PointerDataType(DataTypePtr referencedDataType, int length, DataTypeManager& dtm) : PointerDataType(std::move(referencedDataType), length, &dtm) {}
    /// Substitute only nullable Java manager reference. @param referencedDataType Target. @param length Requested width. @param dtm Nullable borrowed manager.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    PointerDataType(DataTypePtr referencedDataType, int length, DataTypeManager* dtm) : referencedDataType_(std::move(referencedDataType)), length_(length <= 0 ? -1 : length), dataMgr_(dtm) {}
    /// Read source target type. @return Retained reference or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    DataTypePtr getDataType() const override { return referencedDataType_; }
    /// Test original dynamic width. @return True when source width is -1.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    bool hasLanguageDependantLength() const override { return length_ <= 0; }
    /// Read source effective width. @return Explicit width or manager pointer size; null manager uses original4-byte default.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    int getLength() const override { return length_ <= 0 ? (dataMgr_ ? dataMgr_->getDataOrganization().getPointerSize() : 4) : length_; }
    /// Rebuild source stored name after a target rename. @return Source target-name/width combination.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    std::string getName() const override { return constructUniqueName(referencedDataType_, length_); }
    /// Cache source display form, which includes width only for untyped pointers. @return Original pointer display name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    std::string getDisplayName() const override { if (!displayName_) { if (!referencedDataType_) { displayName_ = std::string(POINTER_NAME); if (length_ > 0) *displayName_ += std::to_string(std::bit_cast<std::int32_t>(8U * std::uint32_t(length_))); } else displayName_ = referencedDataType_->getDisplayName() + " *"; } return *displayName_; }
    /// Return the source default label prefix for a pointer-valued datum.
    /// @return `PTR`, before the string value and address are incorporated.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    std::optional<std::string> getDefaultLabelPrefix() const override { return "PTR"; }
    /// Compare source pointer width and target identities. @param dt Candidate. @return Source result for fully supported target cases; unresolved conflict/path recursion fails explicitly.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    bool isEquivalent(const DataTypePtr& dt) const override {
        if (!dt) return false;
        if (dt.get() == this) return true;
        auto p = std::dynamic_pointer_cast<Pointer>(dt);
        if (!p) return false;
        auto otherDataType = p->getDataType();
        if (hasLanguageDependantLength() != p->hasLanguageDependantLength()) return false;
        if (!hasLanguageDependantLength() && getLength() != p->getLength()) return false;
        if (!referencedDataType_) return !otherDataType;
        if (!otherDataType) return false;
        if (referencedDataType_ == otherDataType) return true;
        throw std::logic_error("PointerDataType source DataTypeUtilities identity/conflict-path recursive equivalence is pending");
    }
    /// Read original BuiltIn standard setting definitions for this pointer. @return Mutability definition identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/BuiltIn.java
    std::vector<ghidra::docking::settings::SettingsDefinitionPtr> getSettingsDefinitions() const override { return {MutabilitySettingsDefinition::DEF}; }
    /// Decode source raw unsigned ordinary-space pointer. @param buf Stored bytes. @param size Width1..8. @param targetSpace Target namespace. @return Address or null for invalid width/partial bytes/out-of-bounds.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    static address::AddressPtr getAddressValue(mem::MemBuffer& buf, int size, address::AddressSpace& targetSpace) {
        if (size <= 0 || size > 8) return nullptr;
        std::vector<std::int8_t> bytes(std::size_t(size), 0);
        if (buf.getBytes(bytes, 0) != size) return nullptr;
        std::uint64_t offset = 0;
        for (int i = 0; i < size; ++i) offset |= std::uint64_t(std::uint8_t(bytes[std::size_t(i)])) << ((buf.isBigEndian() ? size - 1 - i : i) * 8);
        try { return targetSpace.getAddress(std::bit_cast<std::int64_t>(offset), true); }
        catch (const address::AddressOutOfBoundsException&) { return nullptr; }
    }
    /// Decode generic source pointer settings only when their dependency is complete. @param buf Stored bytes. @param settings Original instance settings. @param length Original caller length. @return Source pointer value; pending typedef/address-space settings fail explicitly.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    DataTypeValue getValue(mem::MemBuffer& buf, const ghidra::docking::settings::Settings& settings, int length) const override { (void)buf; (void)settings; (void)length; throw std::logic_error("PointerDataType source settings/default-space getAddressValue overload is pending"); }
    /// Construct source manager-sized pointer factory result. @param dt Nullable target type. @param dtm Borrowed required manager. @return New pointer identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    static PointerDataTypePtr getPointer(DataTypePtr dt, DataTypeManager& dtm) { return std::make_shared<PointerDataType>(std::move(dt), dtm); }
    /// Construct source requested-width pointer, falling back to dynamic for widths outside1..8. @param dt Nullable target. @param pointerSize Requested width. @return Newly allocated source pointer.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PointerDataType.java
    static PointerDataTypePtr getPointer(DataTypePtr dt, int pointerSize) { return pointerSize < 1 || pointerSize > 8 ? std::make_shared<PointerDataType>(std::move(dt)) : std::make_shared<PointerDataType>(std::move(dt), pointerSize); }
};
inline const std::shared_ptr<PointerDataType> PointerDataType::dataType = std::make_shared<PointerDataType>();
}
