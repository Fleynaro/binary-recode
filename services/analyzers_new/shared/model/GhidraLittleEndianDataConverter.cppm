/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: transfer GhidraLittleEndianDataConverter's complete-buffer-read checks
// and scalar conversion without sign-extension or host-byte-order dependencies.
export module analyzers_new.model:GhidraLittleEndianDataConverter;
import std;
export import :GhidraDataConverter;

export namespace ghidra::util {
/// Immutable source endian converter; fixed-width reads fail if any requested byte is unavailable.
class GhidraLittleEndianDataConverter final : public GhidraDataConverter {
public:
    /// Original static singleton used by GhidraDataConverter::getInstance.
    static const GhidraLittleEndianDataConverter INSTANCE;
    /// Read all 2 bytes before source endian conversion. @param buf Relative memory view. @param offset First byte. @return Java signed scalar bits; partial reads throw MemoryAccessException.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/util/GhidraLittleEndianDataConverter.java
    std::int16_t getShort(program::model::mem::MemBuffer& buf, int offset) const override {
        std::array<std::int8_t, 2> bytes{};
        if (buf.getBytes(bytes, offset) != 2) throw program::model::mem::MemoryAccessException();
        std::uint16_t value = 0;
        for (int i = 0; i < 2; ++i) value = std::uint16_t(value | (std::uint16_t(std::uint8_t(bytes[std::size_t(i)])) << (i) * 8));
        return std::bit_cast<std::int16_t>(value);
    }
    /// Read all 4 bytes before source endian conversion. @param buf Relative memory view. @param offset First byte. @return Java signed scalar bits; partial reads throw MemoryAccessException.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/util/GhidraLittleEndianDataConverter.java
    std::int32_t getInt(program::model::mem::MemBuffer& buf, int offset) const override {
        std::array<std::int8_t, 4> bytes{};
        if (buf.getBytes(bytes, offset) != 4) throw program::model::mem::MemoryAccessException();
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i) value = std::uint32_t(value | (std::uint32_t(std::uint8_t(bytes[std::size_t(i)])) << (i) * 8));
        return std::bit_cast<std::int32_t>(value);
    }
    /// Read all 8 bytes before source endian conversion. @param buf Relative memory view. @param offset First byte. @return Java signed scalar bits; partial reads throw MemoryAccessException.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/util/GhidraLittleEndianDataConverter.java
    std::int64_t getLong(program::model::mem::MemBuffer& buf, int offset) const override {
        std::array<std::int8_t, 8> bytes{};
        if (buf.getBytes(bytes, offset) != 8) throw program::model::mem::MemoryAccessException();
        std::uint64_t value = 0;
        for (int i = 0; i < 8; ++i) value = std::uint64_t(value | (std::uint64_t(std::uint8_t(bytes[std::size_t(i)])) << (i) * 8));
        return std::bit_cast<std::int64_t>(value);
    }
};
inline const GhidraLittleEndianDataConverter GhidraLittleEndianDataConverter::INSTANCE{};
}

