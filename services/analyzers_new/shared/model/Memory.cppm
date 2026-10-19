/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve discontiguous mapped memory and initialized/readable region distinctions.
// These are original abstract model contracts; concrete storage and behavioral
// dependencies remain explicit and cannot produce successful placeholder results.
export module analyzers_new.model:Memory;
import std;
export import :ModelTypes;
export import :MemoryBlock;

export namespace ghidra::program::model::mem {

/// Preserve discontiguous mapped memory and initialized/readable region distinctions.
class Memory : public address::AddressSetView {
public:
    /// Destroy a concrete Memory through its source interface.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual ~Memory() = default;
    /// Read owning Program identity. @return Program retaining this memory.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual listing::Program& getProgram() const = 0;
    /// Read processor byte order. @return Original memory byte-order policy.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual bool isBigEndian() const = 0;
    /// Read memory blocks in source address order. @return Existing block identities.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual std::vector<MemoryBlockPtr> getBlocks() const = 0;
    /// Read containing block. @param addr Candidate. @return Existing block or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual MemoryBlockPtr getBlock(const address::AddressPtr& addr) const = 0;
    /// Read named block. @param blockName Exact source name. @return Existing block or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual MemoryBlockPtr getBlock(std::string_view blockName) const = 0;
    /// Read source readable loaded initialization inventory. @return Memory-owned view, excluding uninitialized and nonloaded bytes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual const address::AddressSetView& getLoadedAndInitializedAddressSet() const = 0;
    /// Read all initialized mapped bytes. @return Memory-owned view including initialized nonloaded spaces.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual const address::AddressSetView& getAllInitializedAddressSet() const = 0;
    /// Read executable mapped byte inventory. @return Snapshot retaining complete source block ranges.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual address::AddressSet getExecuteSet() const = 0;
    /// Test source EXTERNAL block containment. @param addr Candidate memory address. @return False for nonmemory spaces or no EXTERNAL block.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual bool isExternalBlockAddress(const address::AddressPtr& addr) const = 0;
    /// Read one initialized byte. @param addr Nonnull mapped byte. @return Signed source byte; inaccessible bytes throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual std::int8_t getByte(const address::AddressPtr& addr) const = 0;
    /// Read across source-adjacent blocks. @param addr First byte. @param bytes Destination. @return Bytes read, possibly partial; initial unreadable bytes throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual int getBytes(const address::AddressPtr& addr, std::span<std::int8_t> bytes) const = 0;
    /// Read into Java-array-compatible slice. @param addr First byte. @param bytes Destination array. @param dIndex First destination index. @param size Requested bytes. @return Copied count with source boundary validation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual int getBytes(const address::AddressPtr& addr, std::vector<std::int8_t>& bytes, int dIndex, int size) const = 0;
    /// Read one source-endian Java short. @param addr First of two readable bytes. @return Exact signed bit pattern.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual std::int16_t getShort(const address::AddressPtr& addr) const = 0;
    /// Read explicit-endian short. @param addr First byte. @param isBigEndian Selected byte order. @return Source bit pattern.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual std::int16_t getShort(const address::AddressPtr& addr, bool isBigEndian) const = 0;
    /// Read one source-endian Java int. @param addr First of four readable bytes. @return Exact signed bit pattern.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual std::int32_t getInt(const address::AddressPtr& addr) const = 0;
    /// Read explicit-endian int. @param addr First byte. @param isBigEndian Selected byte order. @return Source bit pattern.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual std::int32_t getInt(const address::AddressPtr& addr, bool isBigEndian) const = 0;
    /// Read one source-endian Java long. @param addr First of eight readable bytes. @return Exact signed bit pattern.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual std::int64_t getLong(const address::AddressPtr& addr) const = 0;
    /// Read explicit-endian long. @param addr First byte. @param isBigEndian Selected byte order. @return Source bit pattern.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/Memory.java
    virtual std::int64_t getLong(const address::AddressPtr& addr, bool isBigEndian) const = 0;
};
}

