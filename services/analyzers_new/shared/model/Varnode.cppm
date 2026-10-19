/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: Transfer the raw/free varnode used by symbolic propagation:
// storage address/width, encoded-space classification, signed wrapping overlap,
// trimming, identity/value equality, and Java hash. This class deliberately keeps
// the source free-varnode null data-flow answers; AST graph/stream codecs are separate.
export module analyzers_new.model:Varnode;
import std;
export import :AddressSetView;
export namespace ghidra::program::model::pcode {
using namespace ghidra::program::model::address;
class PcodeOp;
class HighVariable;
/// Nullable raw p-code operation identity.
using PcodeOpPtr=std::shared_ptr<PcodeOp>;
class Varnode;
/// Nullable raw variable identity; equals preserves source storage-value equality.
using VarnodePtr=std::shared_ptr<Varnode>;
/// Raw variable storage, independent of a decompiler syntax/data-flow graph.
class Varnode {
    /// Exact source constant truncation masks, indexed by byte width0through8.
    static constexpr std::array<std::uint64_t,9> masks={0,0xff,0xffff,0xffffff,0xffffffff,0xffffffffff,0xffffffffffff,0xffffffffffffff,0xffffffffffffffff};
    /// Original storage address identity.
    AddressPtr address;
    /// Original byte width, not validated or normalized by constructors.
    std::int32_t size;
    /// Cached source address-space encoded ID.
    std::int32_t spaceID;
    /// Cached offset bits, mutated only by source trim().
    std::int64_t offset;
    /// Apply source long range-end arithmetic without native overflow UB.
    /// @param start Inclusive first offset. @param length Original byte size.
    /// @return Source signed wrapped last offset, or start for nonpositive length.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    static std::int64_t endOffset(std::int64_t start,std::int32_t length){return length>0?std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(start)+static_cast<std::uint64_t>(static_cast<std::int64_t>(length))-1U):start;}
    /// Preserve the source signed-offset overlap test and its wrap branches.
    /// @param otherOffset Other inclusive start. @param otherEndOffset Other inclusive end.
    /// @return Original range-intersection result.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    bool rangeIntersects(std::int64_t otherOffset,std::int64_t otherEndOffset)const{auto end=endOffset(offset,size);if(offset>end){if(otherOffset>otherEndOffset)return true;return offset<=otherEndOffset;}if(otherOffset>otherEndOffset)return end>=otherOffset;return offset<=otherEndOffset&&end>=otherOffset;}
public:
    /// Original decoded-join value shape; no join-space stream decoding is advertised yet.
    struct Join {
        /// Ordered logical pieces forming the joined varnode.
        std::vector<VarnodePtr> pieces;
        /// Logical whole size in bytes, possibly differing from summed physical widths.
        std::int32_t logicalSize=0;
    };
    /// Retain raw storage address and cache its original space/offset bits.
    /// @param a Source storage address. @param sz Byte width, unchanged by constructor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    Varnode(AddressPtr a,std::int32_t sz):address(std::move(a)),size(sz),spaceID(address->getAddressSpace().getSpaceID()),offset(address->getOffset()){}
    /// Preserve source symbol-key constructor which deliberately ignores that key.
    /// @param a Storage address. @param sz Byte width. @param symbolKey Unused source key.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    Varnode(AddressPtr a,std::int32_t sz,std::int32_t symbolKey):Varnode(std::move(a),sz){}
    /// Retain source subclass extensibility for AST-specific varnodes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java (native lifetime bridge)
    virtual ~Varnode()=default;
    /// Read byte width. @return Original constructor size.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    std::int32_t getSize()const{return size;}
    /// Read encoded space ID. @return Original type/width/unique-index bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    std::int32_t getSpace()const{return spaceID;}
    /// Read retained raw address. @return Original shared address identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    AddressPtr getAddress()const{return address;}
    /// Read cached byte offset. @return Original signed long bit pattern.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    std::int64_t getOffset()const{return offset;}
    /// Read addressable-word offset through the underlying source address.
    /// @return Source word offset, which is distinct on non-byte-addressed spaces.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    std::int64_t getWordOffset()const{return address->getAddressableWordOffset();}
    /// Preserve the raw varnode's source free-state answer.
    /// @return True; derived AST nodes may override.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual bool isFree()const{return true;}
    /// Test source same-ID/signed-range containment, including constant/hash equality cases.
    /// @param addr Candidate address. @return Original containment result.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    bool contains(const AddressPtr& addr)const{if(spaceID!=addr->getAddressSpace().getSpaceID())return false;if(isConstant()||isHash())return offset==addr->getOffset();auto end=endOffset(offset,size);auto candidate=addr->getOffset();if(offset>end)return offset<=candidate;return offset<=candidate&&end>=candidate;}
    /// Test source varnode range overlap.
    /// @param varnode Other raw storage. @return Original same-space intersection result.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    bool intersects(const VarnodePtr& varnode)const{if(spaceID!=varnode->spaceID)return false;if(isConstant()||isHash())return offset==varnode->getOffset();return rangeIntersects(varnode->offset,endOffset(varnode->offset,varnode->size));}
    /// Check endian-sensitive most-significant-piece contiguity using space identity.
    /// @param lo Less significant source piece. @param bigEndian Significance direction.
    /// @return Original modulo-space adjacent storage result.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    bool isContiguous(const VarnodePtr& lo,bool bigEndian)const{auto& space=address->getAddressSpace();if(&space!=&lo->address->getAddressSpace())return false;if(bigEndian){auto next=space.truncateOffset(std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(offset)+static_cast<std::uint64_t>(static_cast<std::int64_t>(size))));if(next==lo->offset)return true;}else{auto next=space.truncateOffset(std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(lo->offset)+static_cast<std::uint64_t>(static_cast<std::int64_t>(lo->size))));if(next==offset)return true;}return false;}
    /// Test source memory/register overlap with a nullable address-set view.
    /// @param set Nullable discontiguous view. @return False for constant/unique/hash nodes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    bool intersects(const AddressSetView* set)const{if(isConstant()||isUnique()||isHash()||set==nullptr||set->isEmpty())return false;auto ranges=set->getAddressRanges();while(ranges.hasNext()){auto range=ranges.next();auto min=range->getMinAddress();if(min->getAddressSpace().getSpaceID()!=spaceID)continue;if(rangeIntersects(min->getOffset(),range->getMaxAddress()->getOffset()))return true;}return false;}
    /// Test source RAM encoded type. @return True for TYPE_RAM only.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    bool isAddress()const{return (spaceID&0x0f)==AddressSpace::TYPE_RAM;}
    /// Test source register encoded type. @return True for TYPE_REGISTER.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    bool isRegister()const{return (spaceID&0x0f)==AddressSpace::TYPE_REGISTER;}
    /// Test source constant encoded type. @return True for TYPE_CONSTANT.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    bool isConstant()const{return (spaceID&0x0f)==AddressSpace::TYPE_CONSTANT;}
    /// Test source temporary encoded type. @return True for TYPE_UNIQUE.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    bool isUnique()const{return (spaceID&0x0f)==AddressSpace::TYPE_UNIQUE;}
    /// Test source hash namespace by exact encoded singleton ID.
    /// @return True only when matching the source HASH_SPACE ID.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    bool isHash()const{return spaceID==AddressSpace::HASH_SPACE->getSpaceID();}
    /// Preserve source raw-varnode answer; no data-flow input exists.
    /// @return False for this raw class.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual bool isInput()const{return false;}
    /// Preserve source raw persistence answer. @return False for the raw class.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual bool isPersistent()const{return false;}
    /// Preserve source raw address-tied answer. @return False for the raw class.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual bool isAddrTied()const{return false;}
    /// Preserve source raw unaffected answer. @return False for the raw class.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual bool isUnaffected()const{return false;}
    /// Preserve the actual source absence of an AST defining operation.
    /// @return Null for the raw/free class, not an unsupported successful engine operation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual PcodeOpPtr getDef()const{return nullptr;}
    /// Preserve source raw descendant absence. @return Null rather than an empty iterator.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual std::shared_ptr<std::vector<PcodeOpPtr>>getDescendants()const{return nullptr;}
    /// Preserve source raw lone-descendant absence. @return Null for the raw class.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual PcodeOpPtr getLoneDescend()const{return nullptr;}
    /// Preserve source raw no-descendant answer. @return True for the raw class.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual bool hasNoDescend()const{return true;}
    /// Preserve source high-level variable absence. @return Null for the raw class.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual std::shared_ptr<HighVariable>getHigh()const{return nullptr;}
    /// Preserve source raw merge-group answer. @return Zero for the raw class.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual std::int16_t getMergeGroup()const{return 0;}
    /// Encode source storage as its documented colon-separated piece text.
    /// @return Original space:0xunsignedoffset:decimalbytes text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    std::string encodePiece()const{return address->getAddressSpace().getName()+":0x"+std::format("{:x}",static_cast<std::uint64_t>(address->getUnsignedOffset()))+":"+std::to_string(size);}
    /// Narrow source constants to their declared width, retaining source address allocation.
    /// @throws std::out_of_range When the original mask lookup is outside width0through8.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    void trim(){if(address->getAddressSpace().getType()==AddressSpace::TYPE_CONSTANT){offset=std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(offset)&masks.at(static_cast<std::size_t>(size)));address=address->getNewAddress(offset);}}
    /// Format raw source storage debug text.
    /// @return Parenthesized space, unsigned hexadecimal offset and decimal byte width.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    std::string toString()const{return "("+address->getAddressSpace().getName()+", 0x"+std::format("{:x}",static_cast<std::uint64_t>(offset))+", "+std::to_string(size)+")";}
    /// Compare source raw storage values, rejecting nonfree AST nodes except self identity.
    /// @param other Nullable varnode object. @return Original free-varnode equality.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual bool equals(const VarnodePtr& other)const{if(other.get()==this)return true;if(!other)return false;if(!other->isFree())return false;return offset==other->getOffset()&&size==other->getSize()&&spaceID==other->getSpace();}
    /// Preserve Java long fold and int hash multiplication/wrapping.
    /// @return Original source signed int hash.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    virtual std::int32_t hashCode()const{auto bits=static_cast<std::uint64_t>(offset);std::uint32_t result=1;result=31U*result+static_cast<std::uint32_t>(bits^(bits>>32));result=31U*result+static_cast<std::uint32_t>(size);result=31U*result+static_cast<std::uint32_t>(spaceID);return std::bit_cast<std::int32_t>(result);}
};
}
