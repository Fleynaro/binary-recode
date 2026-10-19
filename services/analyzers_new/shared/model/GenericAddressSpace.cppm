/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: supply Ghidra's ordinary named address namespace and allocate
// GenericAddress objects per source call. The global standard spaces retain their
// source identities; the HASH predicate must never compare only name/type.
export module analyzers_new.model:GenericAddressSpace;
import std;
export import :AbstractAddressSpace;
export import :GenericAddress;
import :JavaStringSupport;

export namespace ghidra::program::model::address {
/// Ordinary named namespace; owns immutable configuration and cached bound objects.
class GenericAddressSpace : public AbstractAddressSpace {
    /// Source space name, immutable after construction.
    const std::string name_;
protected:
    /// Compute original Java String hash XOR type. @return Java signed int bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddressSpace.java
    std::int32_t computeHashCode() const override {
        return std::bit_cast<std::int32_t>(std::uint32_t(internal::javaStringHash(name_)) ^ std::uint32_t(getType()));
    }
    /// Allocate source's unchecked reversed-argument constructor. @param offset Raw Java long offset bits. @return Fresh immutable GenericAddress.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddressSpace.java
    AddressPtr getUncheckedAddress(std::int64_t offset) override { return std::make_shared<GenericAddress>(offset, *this); }
public:
    /// Construct a byte-addressed namespace. @param name Stable namespace name. @param size Word-offset width. @param type Original type tag. @param unique Language unique index.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddressSpace.java
    GenericAddressSpace(std::string name, int size, int type, int unique) : GenericAddressSpace(std::move(name), size, 1, type, unique) {}
    /// Construct with a display preference. @param name Stable namespace name. @param size Address width. @param type Original type. @param unique Unique index. @param showSpaceName Include prefixes in default display.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddressSpace.java
    GenericAddressSpace(std::string name, int size, int type, int unique, bool showSpaceName) : GenericAddressSpace(std::move(name), size, 1, type, unique) { setShowSpaceName(showSpaceName); }
    /// Construct a source word-addressed namespace. @param name Stable name. @param size Word-offset bits. @param unitSize Bytes per word. @param type Original type tag. @param unique Unique index.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddressSpace.java
    GenericAddressSpace(std::string name, int size, int unitSize, int type, int unique) : AbstractAddressSpace(size, unitSize, type, unique), name_(std::move(name)) {}
    /// Read source name. @return Immutable string owned by this namespace.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddressSpace.java
    const std::string& getName() const override { return name_; }
    using AbstractAddressSpace::getAddress;
    /// Allocate a validated GenericAddress without overlay translation. @param offset Source byte-offset bits. @return Fresh address; throws for invalid offset.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddressSpace.java
    AddressPtr getAddressInThisSpaceOnly(std::int64_t offset) override { return std::make_shared<GenericAddress>(*this, offset); }
};

inline const std::shared_ptr<AddressSpace> AddressSpace::OTHER_SPACE = std::make_shared<GenericAddressSpace>("OTHER", 64, AddressSpace::TYPE_OTHER, 1);
inline const std::shared_ptr<AddressSpace> AddressSpace::EXTERNAL_SPACE = std::make_shared<GenericAddressSpace>("EXTERNAL", 32, AddressSpace::TYPE_EXTERNAL, 0);
inline const std::shared_ptr<AddressSpace> AddressSpace::VARIABLE_SPACE = std::make_shared<GenericAddressSpace>("VARIABLE", 32, AddressSpace::TYPE_VARIABLE, 0);
inline const std::shared_ptr<AddressSpace> AddressSpace::HASH_SPACE = std::make_shared<GenericAddressSpace>("HASH", 60, AddressSpace::TYPE_UNKNOWN, 0);
inline const std::shared_ptr<AddressSpace> AddressSpace::DEFAULT_REGISTER_SPACE = std::make_shared<GenericAddressSpace>("REGISTER", 32, AddressSpace::TYPE_REGISTER, 0);
}
