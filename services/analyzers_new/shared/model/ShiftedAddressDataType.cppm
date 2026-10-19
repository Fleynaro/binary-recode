/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: decode compiler-shifted pointer values for address-table data.
// This manager-bound built-in keeps storage width, pointer shift, byte order and
// target-space bounds together, so a shifted pointer is not mistaken for an ordinary
// pointer or fabricated when its stored bytes cannot encode a valid address.
export module analyzers_new.model:ShiftedAddressDataType;
import std;
export import :DataType;
export import :DataTypeManager;
export import :MemBuffer;
export import :Address;
export import :AddressSpace;
export import :AddressOutOfBoundsException;
export import :SegmentedAddressSpace;

export namespace ghidra::program::model::data {

/// Built-in address datatype whose stored value is shifted by compiler organization.
class ShiftedAddressDataType final : public DataType {
    /// Borrowed datatype manager supplying the compiler's pointer width and shift.
    DataTypeManager* manager_;

public:
    /// Default fallback identity for source call sites without a manager-bound instance.
    static const std::shared_ptr<ShiftedAddressDataType> dataType;

    /// Construct with the source default pointer organization.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ShiftedAddressDataType.java
    ShiftedAddressDataType() : manager_(nullptr) {}

    /// Construct with a borrowed compiler organization for one Program.
    /// @param manager Program-owned datatype manager; it must outlive this type instance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ShiftedAddressDataType.java
    explicit ShiftedAddressDataType(DataTypeManager& manager) : manager_(&manager) {}

    /// Return the compiler pointer storage width.
    /// @return Manager width, or the source default four bytes when no manager is bound.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ShiftedAddressDataType.java
    int getLength() const override {
        return manager_ ? manager_->getDataOrganization().getPointerSize() : 4;
    }

    /// Return the source built-in name.
    /// @return `ShiftedAddress`.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ShiftedAddressDataType.java
    std::string getName() const override { return "ShiftedAddress"; }

    /// Return the source display spelling.
    /// @return Same built-in name as `getName()`.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/BuiltIn.java
    std::string getDisplayName() const override { return getName(); }

    /// Compare built-in datatype identities.
    /// @param candidate Candidate type, possibly null.
    /// @return True only for another ShiftedAddressDataType.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ShiftedAddressDataType.java
    bool isEquivalent(const DataTypePtr& candidate) const override {
        return std::dynamic_pointer_cast<ShiftedAddressDataType>(candidate) != nullptr;
    }

    /// Decode a compiler-shifted pointer from the memory buffer.
    /// @param buf Buffer positioned at the stored pointer bytes.
    /// @param settings Source instance settings, unused by address decoding.
    /// @param length Listing length, unused because compiler organization controls width.
    /// @return Address in the buffer's own space, or null address when bytes/space reject it.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ShiftedAddressDataType.java
    DataTypeValue getValue(mem::MemBuffer& buf, const ghidra::docking::settings::Settings& settings,
        int length) const override {
        (void)settings;
        (void)length;
        const int shift = manager_ ? manager_->getDataOrganization().getPointerShift() : 0;
        auto address = buf.getAddress();
        if (!address) return address::AddressPtr{};
        if (dynamic_cast<address::SegmentedAddressSpace*>(&address->getAddressSpace())) {
            return address::AddressPtr{};
        }
        return getAddressValue(buf, getLength(), shift, address->getAddressSpace());
    }

    /// Decode and shift a bounded pointer value in a caller-selected space.
    /// @param buf Source byte buffer.
    /// @param size Stored pointer width in bytes, restricted to one through eight.
    /// @param shift Left shift applied to the raw bit pattern.
    /// @param targetSpace Address space used to validate the result.
    /// @return A new address or null address for invalid width, partial bytes, or bounds failure.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ShiftedAddressDataType.java
    static address::AddressPtr getAddressValue(mem::MemBuffer& buf, int size, int shift,
        address::AddressSpace& targetSpace) {
        if (size <= 0 || size > 8) return nullptr;
        auto sourceAddress = buf.getAddress();
        if (sourceAddress && dynamic_cast<address::SegmentedAddressSpace*>(&sourceAddress->getAddressSpace())) return nullptr;
        std::array<std::int8_t, 8> bytes{};
        if (buf.getBytes(std::span<std::int8_t>(bytes.data(), std::size_t(size)), 0) != size) return nullptr;
        std::uint64_t value = 0;
        for (int index = 0; index < size; ++index) {
            const auto byte = std::uint8_t(bytes[std::size_t(index)]);
            const auto byteIndex = buf.isBigEndian() ? size - 1 - index : index;
            value |= std::uint64_t(byte) << (byteIndex * 8);
        }
        value <<= std::uint32_t(shift) & 63U;
        try {
            return targetSpace.getAddress(std::bit_cast<std::int64_t>(value), true);
        }
        catch (const address::AddressOutOfBoundsException&) {
            return nullptr;
        }
        catch (const std::invalid_argument&) {
            return nullptr;
        }
    }

    /// Return the source shifted-address type's empty settings-definition set.
    /// @return No settings definitions, matching the original static empty array.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ShiftedAddressDataType.java
    std::vector<ghidra::docking::settings::SettingsDefinitionPtr> getSettingsDefinitions() const override { return {}; }
};

/// Preserve the original default built-in singleton.
inline const std::shared_ptr<ShiftedAddressDataType> ShiftedAddressDataType::dataType =
    std::make_shared<ShiftedAddressDataType>();

}
