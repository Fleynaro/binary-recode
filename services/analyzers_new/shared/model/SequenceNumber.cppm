/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: Preserve raw p-code operation identity, immutable instruction
// address, mutable source time/order fields, ordering, debug display and hash.
// Stream codec APIs require the separate original Encoder/Decoder dependency.
export module analyzers_new.model:SequenceNumber;
import std;
export import :Address;
export namespace ghidra::program::model::pcode {
using ghidra::program::model::address::AddressPtr;
/// Source operation sub-address retaining its instruction address identity.
class SequenceNumber {
    /// Original instruction address reference.
    AddressPtr pc;
    /// Distinguishes operations at one instruction; source setTime may mutate it.
    std::int32_t uniq;
    /// Relative block order; deliberately excluded from source hash and equality.
    std::int32_t order=0;
public:
    /// Retain source address and operation sub-address without normalization.
    /// @param instrAddr Instruction address. @param sequenceNum Operation unique index.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    SequenceNumber(AddressPtr instrAddr,std::int32_t sequenceNum):pc(std::move(instrAddr)),uniq(sequenceNum){}
    /// Read instruction target. @return Exact retained address reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    AddressPtr getTarget()const{return pc;}
    /// Read source operation sub-address. @return Original signed int index.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    std::int32_t getTime()const{return uniq;}
    /// Replace source operation sub-address. @param t New signed index.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    void setTime(std::int32_t t){uniq=t;}
    /// Read current source block order. @return Mutable relative position.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    std::int32_t getOrder()const{return order;}
    /// Replace source block order. @param o New relative position.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    void setOrder(std::int32_t o){order=o;}
    /// Compare address values and operation sub-address, ignoring mutable order.
    /// @param other Nullable source sequence object. @return Original equality.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    bool equals(const std::shared_ptr<SequenceNumber>& other)const{return other&&pc->equals(other->pc)&&uniq==other->uniq;}
    /// Compare source instruction address, then signed operation sub-address.
    /// @param sq Other source sequence. @return Negative/zero/positive source ordering.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    std::int32_t compareTo(const std::shared_ptr<SequenceNumber>& sq)const{auto val=pc->compareTo(sq->pc);if(val!=0)return val;if(uniq<sq->uniq)return -1;if(sq->uniq<uniq)return 1;return 0;}
    /// Format source sequence debug representation using unsigned hexadecimal offset bits.
    /// @return Original parenthesized space, offset, time and order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    std::string toString()const{return "("+pc->getAddressSpace().getName()+", 0x"+std::format("{:x}",static_cast<std::uint64_t>(pc->getOffset()))+", "+std::to_string(uniq)+", "+std::to_string(order)+")";}
    /// Preserve wrapping address hash plus sub-address, excluding order.
    /// @return Original Java int hash.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java
    std::int32_t hashCode()const{return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(pc->hashCode())+static_cast<std::uint32_t>(uniq));}
};
/// Shared source sequence identity, mutated through PcodeOp setTime/setOrder.
using SequenceNumberPtr=std::shared_ptr<SequenceNumber>;
}
