/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve code-unit lookup, undefined-data views and listing mutation contracts.
// This source interface is abstract. Concrete in-memory storage behavior is a
// separate dependency; no pending operation reports fabricated success.
export module analyzers_new.model:Listing;
import std;
export import :ModelTypes;
export import :JavaIterator;
export import :Instruction;
export import :Data;
export import :FunctionManager;

export namespace ghidra::program::model::listing {
/// Original persisted code-unit comment categories.
enum class CommentType { EOL = 0, PRE = 1, POST = 2, PLATE = 3, REPEATABLE = 4 };
/// Preserve code-unit lookup, undefined-data views and listing mutation contracts.
class Listing {
public:
    /// Destroy a concrete Listing through its original polymorphic boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual ~Listing() = default;
    /// Count stored instruction records, excluding undefined data and instruction offcuts. @return Original Java long instruction count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual std::int64_t getNumInstructions() const = 0;
    /// Count explicitly defined data records, excluding synthetic undefined bytes and child components. @return Original Java long defined-data count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual std::int64_t getNumDefinedData() const = 0;
    /// Look up instruction start. @param addr Exact address value. @return Existing instruction or null; offcuts do not match.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual InstructionPtr getInstructionAt(const address::AddressPtr& addr) const = 0;
    /// Look up instruction/offcut membership. @param addr Any byte address. @return Containing instruction or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual InstructionPtr getInstructionContaining(const address::AddressPtr& addr) const = 0;
    /// Look up next instruction start. @param addr Exclusive source start. @return Nearest later instruction or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual InstructionPtr getInstructionAfter(const address::AddressPtr& addr) const = 0;
    /// Look up previous instruction start. @param addr Exclusive source start. @return Nearest earlier instruction or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual InstructionPtr getInstructionBefore(const address::AddressPtr& addr) const = 0;
    /// Look up explicit or undefined data start. @param addr Exact source address. @return Source data unit or null on instruction/offcut.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual DataPtr getDataAt(const address::AddressPtr& addr) const = 0;
    /// Look up explicit/undefined containing data. @param addr Byte location. @return Source data unit or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual DataPtr getDataContaining(const address::AddressPtr& addr) const = 0;
    /// Look up defined data at exact start. @param addr Candidate address. @return Explicit data or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual DataPtr getDefinedDataAt(const address::AddressPtr& addr) const = 0;
    /// Look up defined data including offcuts. @param addr Candidate byte. @return Containing explicit data or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual DataPtr getDefinedDataContaining(const address::AddressPtr& addr) const = 0;
    /// Look up source undefined unit. @param addr Candidate byte. @return Undefined Data or null when unmapped/defined.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual DataPtr getUndefinedDataAt(const address::AddressPtr& addr) const = 0;
    /// Look up exact instruction/data/undefined start. @param addr Candidate. @return Source unit or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual CodeUnitPtr getCodeUnitAt(const address::AddressPtr& addr) const = 0;
    /// Look up containing instruction/data/undefined unit. @param addr Candidate byte. @return Source unit or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual CodeUnitPtr getCodeUnitContaining(const address::AddressPtr& addr) const = 0;
    /// Iterate instructions intersecting source restriction. @param set Address restriction. @param forward Direction. @return Source instruction cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual InstructionIterator getInstructions(const address::AddressSetView& set, bool forward) const = 0;
    /// Iterate instructions from an address. @param start Inclusive source bound. @param forward Direction. @return Source instruction cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual InstructionIterator getInstructions(const address::AddressPtr& start, bool forward) const = 0;
    /// Iterate defined data with source start/intersection semantics. @param set Restriction. @param forward Direction. @return Source data cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual DataIterator getDefinedData(const address::AddressSetView& set, bool forward) const = 0;
    /// Iterate defined data from a value. @param start Inclusive bound. @param forward Direction. @return Source data cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual DataIterator getDefinedData(const address::AddressPtr& start, bool forward) const = 0;
    /// Iterate function entries through source listing delegation. @param set Entry restriction. @param forward Direction. @return Source cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual FunctionIterator getFunctions(const address::AddressSetView& set, bool forward) const = 0;
    /// Read containing function through manager delegation. @param addr Body byte. @return Function or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual FunctionPtr getFunctionContaining(const address::AddressPtr& addr) const = 0;
    /// Read a function with an exact entry point.
    /// @param addr Candidate entry address.
    /// @return Function registered at that exact entry or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java (getFunctionAt)
    virtual FunctionPtr getFunctionAt(const address::AddressPtr& addr) const = 0;
    /// Iterate instruction, defined-data and undefined-data units intersecting a source address set.
    /// @param set Inclusive address selection.
    /// @param forward Address iteration direction.
    /// @return Source code-unit cursor, including synthetic undefined bytes in loaded memory.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java (getCodeUnits(AddressSetView,boolean))
    virtual CodeUnitIterator getCodeUnits(const address::AddressSetView& set, bool forward) const = 0;
    /// Test complete undefined region with source mapping semantics. @param start Inclusive first byte. @param end Inclusive last byte. @return True when original listing permits definition.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual bool isUndefined(const address::AddressPtr& start, const address::AddressPtr& end) const = 0;
    /// Create source data including dynamic length/reference effects. @param addr Start. @param dataType Type. @return Created data; overlap/length failures throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual DataPtr createData(const address::AddressPtr& addr, const data::DataTypePtr& dataType) = 0;
    /// Create data with explicit source length. @param addr Start. @param dataType Type. @param length Byte count or source default sentinel. @return Created data or original error.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual DataPtr createData(const address::AddressPtr& addr, const data::DataTypePtr& dataType, int length) = 0;
    /// Clear code units and dependent state in source order. @param startAddr Inclusive first byte. @param endAddr Inclusive last byte. @param clearContext Clear context when true.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual void clearCodeUnits(const address::AddressPtr& startAddr, const address::AddressPtr& endAddr, bool clearContext) = 0;
    /// Set code-unit comment and source event. @param address Unit start. @param commentType Source comment category. @param comment New text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java
    virtual void setComment(const address::AddressPtr& address, CommentType commentType, std::string comment) = 0;
};
}
