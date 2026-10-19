/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: retain the source converter boundary that requires complete
// scalar reads from MemBuffer. Concrete endian converters preserve source partial-read errors.
export module analyzers_new.model:GhidraDataConverter;
import std;
export import :MemBuffer;

export namespace ghidra::util {
/// Source byte-order conversion interface used by MemoryBufferImpl scalar reads.
class GhidraDataConverter {
public:
    /// Destroy an endian converter through its original interface.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/util/GhidraDataConverter.java
    virtual ~GhidraDataConverter() = default;
    /// Select original immutable endian converter. @param isBigEndian Source byte order. @return Static converter identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/util/GhidraDataConverter.java
    static const GhidraDataConverter& getInstance(bool isBigEndian);
    /// Read a complete source short. @param buf Source relative memory. @param offset First byte. @return Two-byte signed bits; short reads throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/util/GhidraDataConverter.java
    virtual std::int16_t getShort(program::model::mem::MemBuffer& buf, int offset) const = 0;
    /// Read a complete source int. @param buf Source relative memory. @param offset First byte. @return Four-byte signed bits; short reads throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/util/GhidraDataConverter.java
    virtual std::int32_t getInt(program::model::mem::MemBuffer& buf, int offset) const = 0;
    /// Read a complete source long. @param buf Source relative memory. @param offset First byte. @return Eight-byte signed bits; short reads throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/util/GhidraDataConverter.java
    virtual std::int64_t getLong(program::model::mem::MemBuffer& buf, int offset) const = 0;
};
}
