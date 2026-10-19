/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: retain source memory-buffer relative reads and Java default
// unsigned/variable-width helpers. Mutating a buffer's origin is deliberately absent
// from this read interface; MemoryBufferImpl supplies that separate responsibility.
export module analyzers_new.model:MemBuffer;
import std;
export import :Memory;
export import :MemoryAccessException;

export namespace ghidra::program::model::mem {
/// Read interface for memory at a fixed origin, with implementation-defined caching.
class MemBuffer {
public:
    /// Destroy a polymorphic source buffer; its memory ownership remains external.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    virtual ~MemBuffer() = default;
    /// Test one readable initialized source byte. @return False only for source memory-access failure.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    virtual bool isInitializedMemory() { try { getByte(0); return true; } catch (const MemoryAccessException&) {} return false; }
    /// Read a signed byte relative to the origin. @param offset Java int displacement. @return Source byte; inaccessible memory throws.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    virtual std::int8_t getByte(int offset) = 0;
    /// Read an unsigned source byte. @param offset Relative byte displacement. @return 0..255 value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    int getUnsignedByte(int offset) { return std::uint8_t(getByte(offset)); }
    /// Read as many available bytes as possible. @param bytes Destination buffer. @param offset Relative first byte. @return Source count, zero for inaccessible range.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    virtual int getBytes(std::span<std::int8_t> bytes, int offset) = 0;
    /// Read buffer origin. @return Retained source address object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    virtual address::AddressPtr getAddress() const = 0;
    /// Read optional backing memory. @return Original memory identity or null for a memoryless implementation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    virtual Memory* getMemory() const = 0;
    /// Read source byte order. @return True for big endian.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    virtual bool isBigEndian() const = 0;
    /// Read source-endian short. @param offset Relative first of two bytes. @return Source signed bit pattern.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    virtual std::int16_t getShort(int offset) = 0;
    /// Read unsigned source short. @param offset Relative first byte. @return 0..65535 value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    int getUnsignedShort(int offset) { return std::uint16_t(getShort(offset)); }
    /// Read source-endian int. @param offset Relative first of four bytes. @return Source signed bit pattern.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    virtual std::int32_t getInt(int offset) = 0;
    /// Read unsigned source int. @param offset Relative first byte. @return Unsigned int magnitude in Java long range.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    std::int64_t getUnsignedInt(int offset) { return std::uint32_t(getInt(offset)); }
    /// Read source-endian long. @param offset Relative first of eight bytes. @return Exact Java long bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    virtual std::int64_t getLong(int offset) = 0;
    /// Read source variable-size signed integer. @param offset Relative first byte. @param len Width 1,2 or4. @return Source signed value; unsupported width throws.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    int getVarLengthInt(int offset, int len) { switch (len) { case 1: return getByte(offset); case 2: return getShort(offset); case 4: return getInt(offset); default: throw MemoryAccessException("Invalid length for read: " + std::to_string(len)); } }
    /// Read source variable-size unsigned integer. @param offset Relative first byte. @param len Width 1,2 or4. @return Source unsigned magnitude; unsupported width throws.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/mem/MemBuffer.java
    std::int64_t getVarLengthUnsignedInt(int offset, int len) { switch (len) { case 1: return getUnsignedByte(offset); case 2: return getUnsignedShort(offset); case 4: return getUnsignedInt(offset); default: throw MemoryAccessException("Invalid length for read: " + std::to_string(len)); } }
};
}
