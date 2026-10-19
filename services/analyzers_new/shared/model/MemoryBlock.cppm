/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve initializedness, permissions and inclusive memory-block bounds.
// These are original abstract model contracts; concrete storage and behavioral
// dependencies remain explicit and cannot produce successful placeholder results.
export module analyzers_new.model:MemoryBlock;
import std;
export import :ModelTypes;


export namespace ghidra::program::model::mem {
/// Original loader-created external placeholder memory-block name.
inline constexpr std::string_view EXTERNAL_BLOCK_NAME = "EXTERNAL";
/// Preserve initializedness, permissions and inclusive memory-block bounds.
class MemoryBlock {
public:
    /// Destroy a concrete MemoryBlock through its source interface.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual ~MemoryBlock() = default;
    /// Read source block start. @return Retained lower endpoint.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual address::AddressPtr getStart() const = 0;
    /// Read inclusive block end. @return Source upper endpoint.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual address::AddressPtr getEnd() const = 0;
    /// Read source complete block range. @return Immutable range wrapper.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual address::AddressRangePtr getAddressRange() const = 0;
    /// Read Java long byte count. @return Source block length.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual std::int64_t getSize() const = 0;
    /// Read block name used by external-block classification. @return Original text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual std::string getName() const = 0;
    /// Test inclusive membership. @param addr Candidate. @return Source same-space block containment.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual bool contains(const address::AddressPtr& addr) const = 0;
    /// Read source read permission. @return Readable flag, distinct from initializedness.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual bool isRead() const = 0;
    /// Read source write permission. @return Writable flag.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual bool isWrite() const = 0;
    /// Read source execute permission. @return Executable flag.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual bool isExecute() const = 0;
    /// Test initialized storage. @return False for BSS/uninitialized regions even if mapped.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual bool isInitialized() const = 0;
    /// Read source artificial memory metadata independently of read/write/execute permission bits.
    /// @return Stored artificial flag, not an inferred property of a PE section.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java (isArtificial)
    virtual bool isArtificial() const = 0;
    /// Read the block's actual overlay address-space identity.
    /// @return True only for an overlay space; unsupported creation remains explicit.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java (isOverlay)
    virtual bool isOverlay() const = 0;
    /// Test whether this block belongs to a loaded memory namespace rather than an auxiliary special region.
    /// @return Source loaded-space classification, independent of initializedness and permissions.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java (isLoaded)
    virtual bool isLoaded() const = 0;
    /// Test mapped-block representation. @return Original byte/bit-mapped state.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual bool isMapped() const = 0;
    /// Read volatile memory classification. @return Original block flag.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual bool isVolatile() const = 0;
    /// Classify loader EXTERNAL block. @return Name equals original EXTERNAL_BLOCK_NAME.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual bool isExternalBlock() const = 0;
    /// Read one initialized byte. @param addr Same-block location. @return Signed Java byte; inaccessible/uninitialized bytes throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual std::int8_t getByte(const address::AddressPtr& addr) const = 0;
    /// Read source partial block bytes. @param addr First byte. @param bytes Destination span. @return Number copied; unreadable initial bytes throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java
    virtual int getBytes(const address::AddressPtr& addr, std::span<std::int8_t> bytes) const = 0;
    /// Preserve Java Object.equals identity semantics for MemoryBlock implementations.
    /// @param other Nullable block reference compared by object identity.
    /// @return True only when both shared handles refer to this exact block object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemoryBlock.java (inherits Object.equals)
    virtual bool equals(const std::shared_ptr<MemoryBlock>& other) const noexcept {
        return this == other.get();
    }
};
}
