// Native decompiler address interface declarations and inline implementations.
export module recode.decompiler:address;
import std;
import :foundation;
import :serialization;

export namespace ghidra {
// Converted declaration source: space_interface.cppm
#ifndef __SPACE_HH__
#define __SPACE_HH__

/// \brief Fundemental address space types
///
/// Every address space must be one of the following core types
enum spacetype {
    IPTR_CONSTANT = 0,  ///< Special space to represent constants
    IPTR_PROCESSOR = 1, ///< Normal spaces modelled by processor
    IPTR_SPACEBASE = 2, ///< addresses = offsets off of base register
    IPTR_INTERNAL = 3,  ///< Internally managed temporary space
    IPTR_FSPEC = 4,     ///< Special internal FuncCallSpecs reference
    IPTR_IOP = 5,       ///< Special internal PcodeOp reference
    IPTR_JOIN = 6       ///< Special virtual space to represent split variables
};

class AddrSpace;
class AddrSpaceManager;
class Address;
struct VarnodeData;
class Translate;
class JoinRecord;

extern AttributeId ATTRIB_BASE;          ///< Marshaling attribute "base"
extern AttributeId ATTRIB_DEADCODEDELAY; ///< Marshaling attribute "deadcodedelay"
extern AttributeId ATTRIB_DELAY;         ///< Marshaling attribute "delay"
extern AttributeId ATTRIB_LOGICALSIZE;   ///< Marshaling attribute "logicalsize"
extern AttributeId ATTRIB_PHYSICAL;      ///< Marshaling attribute "physical"
extern AttributeId ATTRIB_PIECE;         ///< Marshaling attribute "piece"

/// \brief A region where processor data is stored
///
/// An AddrSpace (Address Space) is an arbitrary sequence of
/// bytes where a processor can store data. As is usual with
/// most processors' concept of RAM, an integer offset
/// paired with an AddrSpace forms the address (See Address)
/// of a byte.  The \e size of an AddrSpace indicates the number
/// of bytes that can be separately addressed and is usually
/// described by the number of bytes needed to encode the biggest
/// offset.  I.e. a \e 4-byte address space means that there are
/// offsets ranging from 0x00000000 to 0xffffffff within the space
/// for a total of 2^32 addressable bytes within the space.
/// There can be multiple address spaces, and it is typical to have spaces
///     - \b ram        Modeling the main processor address bus
///     - \b register   Modeling a processors registers
///
/// The processor specification can set up any address spaces it
/// needs in an arbitrary manner, but \e all data manipulated by
/// the processor, which the specification hopes to model, must
/// be contained in some address space, including RAM, ROM,
/// general registers, special registers, i/o ports, etc.
///
/// The analysis engine also uses additional address spaces to
/// model special concepts.  These include
///     - \b const        There is a \e constant address space for
///                       modeling constant values in p-code expressions
///                       (See ConstantSpace)
///     - \b unique       There is always a \e unique address space used
///                       as a pool for temporary registers. (See UniqueSpace)
///
class AddrSpace {
    friend class AddrSpaceManager; // Space container
    friend class Address;

public:
    enum {
        big_endian = 1,             ///< Space is big endian if set, little endian otherwise
        heritaged = 2,              ///< This space is heritaged
        does_deadcode = 4,          ///< Dead-code analysis is done on this space
        programspecific = 8,        ///< Space is specific to a particular loadimage
        reverse_justification = 16, ///< Justification within aligned word is opposite of endianness
        formal_stackspace = 0x20,   ///< Space attached to the formal \b stack \b pointer
        overlay = 0x40,             ///< This space is an overlay of another space
        overlaybase = 0x80,         ///< This is the base space for overlay space(s)
        truncated = 0x100,        ///< Space is truncated from its original size, expect pointers larger than this size
        hasphysical = 0x200,      ///< Has physical memory associated with it
        is_otherspace = 0x400,    ///< Quick check for the OtherSpace derived class
        has_nearpointers = 0x800, ///< Does there exist near pointers into this space
        allows_wrapped_range = 0x1000, ///< A memory range for \b this space can wrap from high addresses to low
        addressable_all = 0x2000,      ///< Pointers can address the entire space
        addressable_none = 0x4000      ///< Pointers do not exist into \b this space
    };

private:
    const Translate* trans;  ///< Processor translator (for register names etc) for this space
    spacetype type;          ///< Type of space (PROCESSOR, CONSTANT, INTERNAL, ...)
    int4 refcount;           ///< Number of managers using this space
    uint4 flags;             ///< Attributes of the space
    char shortcut;           ///< Shortcut character for printing
    uintb highest;           ///< Highest (byte) offset into this space
    uintb pointerLowerBound; ///< Offset below which we don't search for pointers
    uintb pointerUpperBound; ///< Offset above which we don't search for pointers
protected:
    AddrSpaceManager* manage;                     ///< Manager for processor using this space
    string name;                                  ///< Name of this space
    uint4 addressSize;                            ///< Size of an address into this space in bytes
    uint4 wordsize;                               ///< Size of unit being addressed (1=byte)
    int4 minimumPointerSize;                      ///< Smallest size of a pointer into \b this space (in bytes)
    int4 index;                                   ///< An integer identifier for the space
    int4 delay;                                   ///< Delay in heritaging this space
    int4 deadcodedelay;                           ///< Delay before deadcode removal is allowed on this space
    void calcScaleMask(void);                     ///< Calculate scale and mask
    void setFlags(uint4 fl);                      ///< Set a cached attribute
    void clearFlags(uint4 fl);                    ///< Clear a cached attribute
    void decodeBasicAttributes(Decoder& decoder); ///< Read attributes for \b this space from an open XML element
    void truncateSpace(uint4 newsize);

public:
    AddrSpace(AddrSpaceManager* m, const Translate* t, spacetype tp, const string& nm, bool bigEnd, uint4 size,
              uint4 ws, int4 ind, uint4 fl, int4 dl, int4 dead);
    AddrSpace(AddrSpaceManager* m, const Translate* t, spacetype tp); ///< For use with decode
    virtual ~AddrSpace(void) {}                                       ///< The address space destructor
    const string& getName(void) const;                                ///< Get the name
    const Translate* getTrans(void) const;                            ///< Get the processor translator
    spacetype getType(void) const;                                    ///< Get the type of space
    int4 getDelay(void) const;                                        ///< Get number of heritage passes being delayed
    int4 getDeadcodeDelay(void) const;      ///< Get number of passes before deadcode removal is allowed
    int4 getIndex(void) const;              ///< Get the integer identifier
    uint4 getWordSize(void) const;          ///< Get the addressable unit size
    uint4 getAddrSize(void) const;          ///< Get the size of the space
    uintb getHighest(void) const;           ///< Get the highest byte-scaled address
    uintb getPointerLowerBound(void) const; ///< Get lower bound for assuming an offset is a pointer
    uintb getPointerUpperBound(void) const; ///< Get upper bound for assuming an offset is a pointer
    int4 getMinimumPtrSize(void) const;     ///< Get the minimum pointer size for \b this space
    uintb wrapOffset(uintb off) const;      ///< Wrap -off- to the offset that fits into this space
    char getShortcut(void) const;           ///< Get the shortcut character
    bool isHeritaged(void) const;           ///< Return \b true if dataflow has been traced
    bool doesDeadcode(void) const;          ///< Return \b true if dead code analysis should be done on this space
    bool hasPhysical(void) const;           ///< Return \b true if data is physically stored in this
    bool isBigEndian(void) const;           ///< Return \b true if values in this space are big endian
    bool isReverseJustified(void) const;    ///< Return \b true if alignment justification does not match endianness
    bool isFormalStackSpace(void) const;    ///< Return \b true if \b this is attached to the formal \b stack \b pointer
    bool isOverlay(void) const;             ///< Return \b true if this is an overlay space
    bool isOverlayBase(void) const;         ///< Return \b true if other spaces overlay this space
    bool isOtherSpace(void) const;          ///< Return \b true if \b this is the \e other address space
    bool isTruncated(void) const;           ///< Return \b true if this space is truncated from its original size
    bool noHighPtrPossible(void) const;     ///< Return \b true if there can be pointers into \b this space
    bool
    hasNearPointers(void) const; ///< Return \b true if \e near (truncated) pointers into \b this space are possible
    bool
    allowsWrappedRange(void) const; ///< Return \b true if memory range can span high to low addresses in \b this space
    void printOffset(ostream& s, uintb offset) const; ///< Write an address offset to a stream
    JoinRecord* findJoin(uintb offset) const;         ///< Find \e join record for offset in \b this space

    virtual int4 numSpacebase(void) const;                     ///< Number of base registers associated with this space
    virtual const VarnodeData& getSpacebase(int4 i) const;     ///< Get a base register that creates this virtual space
    virtual const VarnodeData& getSpacebaseFull(int4 i) const; ///< Return original spacebase register before truncation
    virtual bool stackGrowsNegative(void) const; ///< Return \b true if a stack in this space grows negative
    virtual AddrSpace* getContain(void) const;   ///< Return this space's containing space (if any)
    virtual int4 overlapJoin(uintb offset, int4 size, AddrSpace* pointSpace, uintb pointOff, int4 pointSkip) const;
    virtual void encodeAttributes(Encoder& encoder, uintb offset) const; ///< Encode address attributes to a stream
    virtual void encodeAttributes(Encoder& encoder, uintb offset,
                                  int4 size) const; ///< Encode an address and size attributes to a stream
    virtual uintb decodeAttributes(Decoder& decoder, uint4& size) const; ///< Recover an offset and size
    virtual void printRaw(ostream& s, uintb offset) const;               ///< Write an address in this space to a stream
    virtual uintb read(const string& s, int4& size) const; ///< Read in an address (and possible size) from a string
    virtual void decode(Decoder& decoder);                 ///< Recover the details of this space from a stream

    static uintb addressToByte(uintb val, uint4 ws);  ///< Scale from addressable units to byte units
    static uintb byteToAddress(uintb val, uint4 ws);  ///< Scale from byte units to addressable units
    static int8 addressToByteInt(int8 val, uint4 ws); ///< Scale int4 from addressable units to byte units
    static int8 byteToAddressInt(int8 val, uint4 ws); ///< Scale int4 from byte units to addressable units
    static bool compareByIndex(const AddrSpace* a, const AddrSpace* b); ///< Compare two spaces by their index
};

/// \brief Special AddrSpace for representing constants during analysis.
///
/// The underlying RTL (See PcodeOp) represents all data in terms of
/// an Address, which is made up of an AddrSpace and offset pair.
/// In order to represent constants in the semantics of the RTL,
/// there is a special \e constant address space.  An \e offset
/// within the address space encodes the actual constant represented
/// by the pair.  I.e. the pair (\b const,4) represents the constant
/// \b 4 within the RTL.  The \e size of the ConstantSpace has
/// no meaning, as we always want to be able to represent an arbitrarily
/// large constant.  In practice, the size of a constant is limited
/// by the offset field of an Address.
class ConstantSpace : public AddrSpace {
public:
    ConstantSpace(AddrSpaceManager* m, const Translate* t); ///< Only constructor
    virtual int4 overlapJoin(uintb offset, int4 size, AddrSpace* pointSpace, uintb pointOff, int4 pointSkip) const;
    virtual void printRaw(ostream& s, uintb offset) const;
    virtual void decode(Decoder& decoder);
    static const string NAME; ///< Reserved name for the address space
    static const int4 INDEX;  ///< Reserved index for constant space
};

/// \brief Special AddrSpace for special/user-defined address spaces
class OtherSpace : public AddrSpace {
public:
    OtherSpace(AddrSpaceManager* m, const Translate* t, int4 ind); ///< Constructor
    OtherSpace(AddrSpaceManager* m, const Translate* t);           ///< For use with decode
    virtual void printRaw(ostream& s, uintb offset) const;
    static const string NAME; ///< Reserved name for the address space
    static const int4 INDEX;  ///< Reserved index for the other space
};

/// \brief The pool of temporary storage registers
///
/// It is convenient both for modelling processor instructions
/// in an RTL and for later transforming of the RTL to have a pool
/// of temporary registers that can hold data but that aren't a
/// formal part of the state of the processor. The UniqueSpace
/// provides a specific location for this pool.  The analysis
/// engine always creates exactly one of these spaces named
/// \b unique.
class UniqueSpace : public AddrSpace {
public:
    UniqueSpace(AddrSpaceManager* m, const Translate* t, int4 ind, uint4 fl); ///< Constructor
    UniqueSpace(AddrSpaceManager* m, const Translate* t);                     ///< For use with decode
    static const string NAME;                                                 ///< Reserved name for the unique space
    static const uint4 SIZE; ///< Fixed size (in bytes) for unique space offsets
};

/// \brief The pool of logically joined variables
///
/// Some logical variables are split across non-contiguous regions of memory. This space
/// creates a virtual place for these logical variables to exist.  Any memory location within this
/// space is backed by 2 or more memory locations in other spaces that physically hold the pieces
/// of the logical value. The database controlling symbols is responsible for keeping track of
/// mapping the logical address in this space to its physical pieces.  Offsets into this space do not
/// have an absolute meaning, the database may vary what offset is assigned to what set of pieces.
class JoinSpace : public AddrSpace {
    static const int4 MAX_PIECES = 64; ///< Maximum number of pieces that can be marshaled in one \e join address
public:
    JoinSpace(AddrSpaceManager* m, const Translate* t, int4 ind);
    virtual int4 overlapJoin(uintb offset, int4 size, AddrSpace* pointSpace, uintb pointOff, int4 pointSkip) const;
    virtual void encodeAttributes(Encoder& encoder, uintb offset) const;
    virtual void encodeAttributes(Encoder& encoder, uintb offset, int4 size) const;
    virtual uintb decodeAttributes(Decoder& decoder, uint4& size) const;
    virtual void printRaw(ostream& s, uintb offset) const;
    virtual uintb read(const string& s, int4& size) const;
    virtual void decode(Decoder& decoder);
    static const string NAME; ///< Reserved name for the join space
};

/// \brief An overlay space.
///
/// A different code and data layout that occupies the same memory as another address space.
/// Some compilers use this concept to increase the logical size of a program without increasing
/// its physical memory requirements.  An overlay space allows the same physical location to contain
/// different code and be labeled with different symbols, depending on context.
/// From the point of view of reverse engineering, the different code and symbols are viewed
/// as a logically distinct space.
class OverlaySpace : public AddrSpace {
    AddrSpace* baseSpace; ///< Space being overlayed
public:
    OverlaySpace(AddrSpaceManager* m, const Translate* t); ///< Constructor
    /// Construct an overlay directly from provider address-space metadata.
    OverlaySpace(AddrSpaceManager* m, const Translate* t, const string& nm, int4 idx, AddrSpace* base);
    virtual AddrSpace* getContain(void) const {
        return baseSpace;
    }
    virtual void decode(Decoder& decoder);
};

/// An internal method for derived classes to set space attributes
/// \param fl is the set of attributes to be set
inline void AddrSpace::setFlags(uint4 fl) {
    flags |= fl;
}

/// An internal method for derived classes to clear space attibutes
/// \param fl is the set of attributes to clear
inline void AddrSpace::clearFlags(uint4 fl) {
    flags &= ~fl;
}

/// Every address space has a (unique) name, which is referred
/// to especially in configuration files via XML.
/// \return the name of this space
inline const string& AddrSpace::getName(void) const {
    return name;
}

/// Every address space is associated with a processor which may have additional objects
/// like registers etc. associated with it. This method returns a pointer to that processor
/// translator
/// \return a pointer to the Translate object
inline const Translate* AddrSpace::getTrans(void) const {
    return trans;
}

///
/// Return the defining type for this address space.
///   - IPTR_CONSTANT for the constant space
///   - IPTR_PROCESSOR for a normal space
///   - IPTR_INTERNAL for the temporary register space
///   - IPTR_FSPEC for special FuncCallSpecs references
///   - IPTR_IOP for special PcodeOp references
/// \return the basic type of this space
inline spacetype AddrSpace::getType(void) const {
    return type;
}

/// If the heritage algorithms need to trace dataflow
/// within this space, the algorithms can delay tracing this
/// space in order to let indirect references into the space
/// resolve themselves.  This method indicates the number of
/// rounds of dataflow analysis that should be skipped for this
/// space to let this resolution happen
/// \return the number of rounds to skip heritage
inline int4 AddrSpace::getDelay(void) const {
    return delay;
}

/// The point at which deadcode removal is performed on varnodes within
/// a space can be set to skip some number of heritage passes, in case
/// not all the varnodes are created within a single pass. This method
/// gives the number of rounds that should be skipped before deadcode
/// elimination begins
/// \return the number of rounds to skip deadcode removal
inline int4 AddrSpace::getDeadcodeDelay(void) const {
    return deadcodedelay;
}

/// Each address space has an associated index that can be used
/// as an integer encoding of the space.
/// \return the unique index
inline int4 AddrSpace::getIndex(void) const {
    return index;
}

/// This method indicates the number of bytes contained in an
/// \e addressable \e unit of this space.  This is almost always
/// 1, but can be any other small integer.
/// \return the number of bytes in a unit
inline uint4 AddrSpace::getWordSize(void) const {
    return wordsize;
}

/// Return the number of bytes needed to represent an offset
/// into this space.  A space with 2^32 bytes has an address
/// size of 4, for instance.
/// \return the size of an address
inline uint4 AddrSpace::getAddrSize(void) const {
    return addressSize;
}

/// Get the highest (byte) offset possible for this space
/// \return the offset
inline uintb AddrSpace::getHighest(void) const {
    return highest;
}

/// Constant offsets are tested against \b this lower bound as a quick filter before
/// attempting to lookup symbols.
/// \return the minimum offset that will be inferred as a pointer
inline uintb AddrSpace::getPointerLowerBound(void) const {
    return pointerLowerBound;
}

/// Constant offsets are tested against \b this upper bound as a quick filter before
/// attempting to lookup symbols.
/// \return the maximum offset that will be inferred as a pointer
inline uintb AddrSpace::getPointerUpperBound(void) const {
    return pointerUpperBound;
}

/// A value of 0 means the size must match exactly. If the space is truncated, or
/// if there exists near pointers, this value may be non-zero.
inline int4 AddrSpace::getMinimumPtrSize(void) const {
    return minimumPointerSize;
}

/// Calculate \e off modulo the size of this address space in
/// order to construct the offset "equivalent" to \e off that
/// fits properly into this space
/// \param off is the offset requested
/// \return the wrapped offset
inline uintb AddrSpace::wrapOffset(uintb off) const {
    if (off <= highest) // Comparison is unsigned
        return off;
    intb mod = (intb)(highest + 1);
    intb res = (intb)off % mod; // remainder is signed
    if (res < 0)                // Remainder may be negative
        res += mod;             // Adding mod guarantees res is in (0,mod)
    return (uintb)res;
}

/// Return a unique short cut character that is associated
/// with this space.  The shortcut character can be used by
/// the read method to quickly specify the space of an address.
/// \return the shortcut character
inline char AddrSpace::getShortcut(void) const {
    return shortcut;
}

/// During analysis, memory locations in most spaces need to
/// have their data-flow traced.  This method returns \b true
/// for these spaces.  For some of the special spaces, like
/// the \e constant space, tracing data flow makes no sense,
/// and this routine will return \b false.
/// \return \b true if this space's data-flow is analyzed
inline bool AddrSpace::isHeritaged(void) const {
    return ((flags & heritaged) != 0);
}

/// Most memory locations should have dead-code analysis performed,
/// and this routine will return \b true.
/// For certain special spaces like the \e constant space, dead-code
/// analysis doesn't make sense, and this routine returns \b false.
inline bool AddrSpace::doesDeadcode(void) const {
    return ((flags & does_deadcode) != 0);
}

/// This routine returns \b true, if, like most spaces, the space
/// has actual read/writeable bytes associated with it.
/// Some spaces, like the \e constant space, do not.
/// \return \b true if the space has physical data in it.
inline bool AddrSpace::hasPhysical(void) const {
    return ((flags & hasphysical) != 0);
}

/// If integer values stored in this space are encoded in this
/// space using the big endian format, then return \b true.
/// \return \b true if the space is big endian
inline bool AddrSpace::isBigEndian(void) const {
    return ((flags & big_endian) != 0);
}

/// Certain architectures or compilers specify an alignment for accessing words within the space
/// The space required for a variable must be rounded up to the alignment. For variables smaller
/// than the alignment, there is the issue of how the variable is "justified" within the aligned
/// word. Usually the justification depends on the endianness of the space, for certain weird
/// cases the justification may be the opposite of the endianness.
inline bool AddrSpace::isReverseJustified(void) const {
    return ((flags & reverse_justification) != 0);
}

/// Currently an architecture can declare only one formal stack pointer.
inline bool AddrSpace::isFormalStackSpace(void) const {
    return ((flags & formal_stackspace) != 0);
}

inline bool AddrSpace::isOverlay(void) const {
    return ((flags & overlay) != 0);
}

inline bool AddrSpace::isOverlayBase(void) const {
    return ((flags & overlaybase) != 0);
}

inline bool AddrSpace::isOtherSpace(void) const {
    return ((flags & is_otherspace) != 0);
}

/// If this method returns \b true, the logical form of this space is truncated from its actual size
/// Pointers may refer to this original size put the most significant bytes are ignored
inline bool AddrSpace::isTruncated(void) const {
    return ((flags & truncated) != 0);
}

inline bool AddrSpace::noHighPtrPossible(void) const {
    return ((flags & addressable_none) != 0);
}

inline bool AddrSpace::hasNearPointers(void) const {
    return ((flags & has_nearpointers) != 0);
}

inline bool AddrSpace::allowsWrappedRange(void) const {
    return ((flags & allows_wrapped_range) != 0);
}

/// Some spaces are "virtual", like the stack spaces, where addresses are really relative to a
/// base pointer stored in a register, like the stackpointer.  This routine will return non-zero
/// if \b this space is virtual and there is 1 (or more) associated pointer registers
/// \return the number of base registers associated with this space
inline int4 AddrSpace::numSpacebase(void) const {
    return 0;
}

/// For virtual spaces, like the stack space, this routine returns the location information for
/// a base register of the space.  This routine will throw an exception if the register does not exist
/// \param i is the index of the base register starting at
/// \return the VarnodeData that describes the register
inline const VarnodeData& AddrSpace::getSpacebase(int4 i) const {
    throw LowlevelError(name + " space is not virtual and has no associated base register");
}

/// If a stack pointer is truncated to fit the stack space, we may need to know the
/// extent of the original register
/// \param i is the index of the base register
/// \return the original register before truncation
inline const VarnodeData& AddrSpace::getSpacebaseFull(int4 i) const {
    throw LowlevelError(name + " has no truncated registers");
}

/// For stack (or other spacebase) spaces, this routine returns \b true if the space can viewed as a stack
/// and a \b push operation causes the spacebase pointer to be decreased (grow negative)
/// \return \b true if stacks grow in negative direction.
inline bool AddrSpace::stackGrowsNegative(void) const {
    return true;
}

/// If this space is virtual, then
/// this routine returns the containing address space, otherwise
/// it returns NULL.
/// \return a pointer to the containing space or NULL
inline AddrSpace* AddrSpace::getContain(void) const {
    return (AddrSpace*)0;
}

/// Given an offset into an address space based on the addressable unit size (wordsize),
/// convert it into a byte relative offset
/// \param val is the offset to convert
/// \param ws is the number of bytes in the addressable word
/// \return the scaled offset
inline uintb AddrSpace::addressToByte(uintb val, uint4 ws) {
    return val * ws;
}

/// Given an offset in an address space based on bytes, convert it
/// into an offset relative to the addressable unit of the space (wordsize)
/// \param val is the offset to convert
/// \param ws is the number of bytes in the addressable word
/// \return the scaled offset
inline uintb AddrSpace::byteToAddress(uintb val, uint4 ws) {
    return val / ws;
}

/// Given an int8 offset into an address space based on the addressable unit size (wordsize),
/// convert it into a byte relative offset
/// \param val is the offset to convert
/// \param ws is the number of bytes in the addressable word
/// \return the scaled offset
inline int8 AddrSpace::addressToByteInt(int8 val, uint4 ws) {
    return val * ws;
}

/// Given an int8 offset in an address space based on bytes, convert it
/// into an offset relative to the addressable unit of the space (wordsize)
/// \param val is the offset to convert
/// \param ws is the number of bytes in the addressable word
/// \return the scaled offset
inline int8 AddrSpace::byteToAddressInt(int8 val, uint4 ws) {
    return val / ws;
}

/// For sorting a sequence of address spaces.
/// \param a is the first space
/// \param b is the second space
/// \return \b true if the first space should come before the second
inline bool AddrSpace::compareByIndex(const AddrSpace* a, const AddrSpace* b) {
    return (a->index < b->index);
}

#endif

// Converted declaration source: address_interface.cppm
#ifndef __ADDRESS_HH__
#define __ADDRESS_HH__

class AddrSpaceManager;

extern AttributeId ATTRIB_FIRST; ///< Marshaling attribute "first"
extern AttributeId ATTRIB_LAST;  ///< Marshaling attribute "last"
extern AttributeId ATTRIB_UNIQ;  ///< Marshaling attribute "uniq"

extern ElementId ELEM_ADDR;      ///< Marshaling element \<addr>
extern ElementId ELEM_RANGE;     ///< Marshaling element \<range>
extern ElementId ELEM_RANGELIST; ///< Marshaling element \<rangelist>
extern ElementId ELEM_REGISTER;  ///< Marshaling element \<register>
extern ElementId ELEM_SEQNUM;    ///< Marshaling element \<seqnum>
extern ElementId ELEM_VARNODE;   ///< Marshaling element \<varnode>

/// \brief A low-level machine address for labelling bytes and data.
///
/// All data that can be manipulated within the processor reverse
/// engineering model can be labelled with an Address. It is
/// simply an address space (AddrSpace) and an offset within that
/// space.  Note that processor registers are typically modelled
/// by creating a dedicated address space for them, as distinct
/// from RAM say, and then specifying certain addresses within the
/// register space that correspond to particular registers. However,
/// an arbitrary address could refer to anything,
/// RAM, ROM, cpu register, data segment, coprocessor, stack,
/// nvram, etc.
/// An Address represents an offset \e only, not an offset and length
class Address {
protected:
    AddrSpace* base; ///< Pointer to our address space
    uintb offset;    ///< Offset (in bytes)
public:
    /// An enum for specifying extremal addresses
    enum mach_extreme {
        m_minimal, ///< Smallest possible address
        m_maximal  ///< Biggest possible address
    };
    Address(mach_extreme ex);          ///< Initialize an extremal address
    Address(void);                     ///< Create an invalid address
    Address(AddrSpace* id, uintb off); ///< Construct an address with a space/offset pair
    Address(const Address& op2);       ///< A copy constructor

    bool isInvalid(void) const;                                  ///< Is the address invalid?
    int4 getAddrSize(void) const;                                ///< Get the number of bytes in the address
    bool isBigEndian(void) const;                                ///< Is data at this address big endian encoded
    void printRaw(ostream& s) const;                             ///< Write a raw version of the address to a stream
    int4 read(const string& s);                                  ///< Read in the address from a string
    AddrSpace* getSpace(void) const;                             ///< Get the address space
    uintb getOffset(void) const;                                 ///< Get the address offset
    char getShortcut(void) const;                                ///< Get the shortcut character for the address space
    Address& operator=(const Address& op2);                      ///< Copy an address
    bool operator==(const Address& op2) const;                   ///< Compare two addresses for equality
    bool operator!=(const Address& op2) const;                   ///< Compare two addresses for inequality
    bool operator<(const Address& op2) const;                    ///< Compare two addresses via their natural ordering
    bool operator<=(const Address& op2) const;                   ///< Compare two addresses via their natural ordering
    Address operator+(int8 off) const;                           ///< Increment address by a number of bytes
    Address operator-(int8 off) const;                           ///< Decrement address by a number of bytes
    friend ostream& operator<<(ostream& s, const Address& addr); ///< Write out an address to stream
    bool isValidRange(uint8 size) const; ///< Is the range properly contained in its address space
    bool containedBy(int4 sz, const Address& op2,
                     int4 sz2) const; ///< Determine if \e op2 range contains \b this range
    int4 justifiedContain(int4 sz, const Address& op2, int4 sz2,
                          bool forceleft) const; ///< Determine if \e op2 is the least significant part of \e this.
    int4 overlap(int4 skip, const Address& op,
                 int4 size) const; ///< Determine how \b this address falls in a given address range
    int4 overlapJoin(int4 skip, const Address& op,
                     int4 size) const; ///< Determine how \b this falls in a possible \e join space address range
    bool isContiguous(int4 sz, const Address& loaddr,
                      int4 losz) const;    ///< Does \e this form a contiguous range with \e loaddr
    bool isConstant(void) const;           ///< Is this a \e constant \e value
    bool highPtrPossible(int4 size) const; ///< Are pointers possible to \b this address
    void renormalize(int4 size);         ///< Make sure there is a backing JoinRecord if \b this is in the \e join space
    bool isJoin(void) const;             ///< Is this a \e join \e value
    void encode(Encoder& encoder) const; ///< Encode \b this to a stream
    void encode(Encoder& encoder, int4 size) const; ///< Encode \b this and a size to a stream

    /// Decode an address from a stream
    static Address decode(Decoder& decoder);

    /// Decode an address and size from a stream
    static Address decode(Decoder& decoder, int4& size);
};

/// \brief A class for uniquely labelling and comparing PcodeOps
///
/// Different PcodeOps generated by a single machine instruction
/// can only be labelled with a single Address. But PcodeOps
/// must be distinguishable and compared for execution order.
/// A SeqNum extends the address for a PcodeOp to include:
///   - A fixed \e time field, which is set at the time the PcodeOp
///     is created. The \e time field guarantees a unique SeqNum
///     for the life of the PcodeOp.
///   - An \e order field, which is guaranteed to be comparable
///     for the execution order of the PcodeOp within its basic
///     block.  The \e order field also provides uniqueness but
///     may change over time if the syntax tree is manipulated.
class SeqNum {
    Address pc;  ///< Program counter at start of instruction
    uintm uniq;  ///< Number to guarantee uniqueness
    uintm order; ///< Number for order comparisons within a block
public:
    SeqNum(void) {}                   ///< Create an invalid sequence number
    SeqNum(Address::mach_extreme ex); ///< Create an extremal sequence number

    /// Create a sequence number with a specific \e time field
    SeqNum(const Address& a, uintm b) : pc(a) {
        uniq = b;
    }

    /// Copy a sequence number
    SeqNum(const SeqNum& op2) : pc(op2.pc) {
        uniq = op2.uniq;
    }

    /// Get the address portion of a sequence number
    const Address& getAddr(void) const {
        return pc;
    }

    /// Get the \e time field of a sequence number
    uintm getTime(void) const {
        return uniq;
    }

    /// Get the \e order field of a sequence number
    uintm getOrder(void) const {
        return order;
    }

    /// Set the \e order field of a sequence number
    void setOrder(uintm ord) {
        order = ord;
    }

    /// Compare two sequence numbers for equality
    bool operator==(const SeqNum& op2) const {
        return (uniq == op2.uniq);
    }

    /// Compare two sequence numbers for inequality
    bool operator!=(const SeqNum& op2) const {
        return (uniq != op2.uniq);
    }

    /// Compare two sequence numbers with their natural order
    bool operator<(const SeqNum& op2) const {
        if (pc == op2.pc)
            return (uniq < op2.uniq);
        return (pc < op2.pc);
    }

    /// Encode a SeqNum to a stream
    void encode(Encoder& encoder) const;

    /// Decode a SeqNum from a stream
    static SeqNum decode(Decoder& decoder);

    /// Write out a SeqNum in human readable form to a stream
    friend ostream& operator<<(ostream& s, const SeqNum& sq);
};

class RangeProperties;

/// \brief A contiguous range of bytes in some address space
class Range {
    friend class RangeList;
    AddrSpace* spc; ///< Space containing range
    uintb first;    ///< Offset of first byte in \b this Range
    uintb last;     ///< Offset of last byte in \b this Range
public:
    /// \brief Construct a Range from offsets
    ///
    /// Offsets must expressed in \e bytes as opposed to addressable \e words
    /// \param s is the address space containing the range
    /// \param f is the offset of the first byte in the range
    /// \param l is the offset of the last byte in the range
    Range(AddrSpace* s, uintb f, uintb l) {
        spc = s;
        first = f;
        last = l;
    }
    Range(void) {} ///< Constructor for use with decode
    Range(const RangeProperties& properties,
          const AddrSpaceManager* manage); ///< Construct range out of basic properties
    AddrSpace* getSpace(void) const {
        return spc;
    } ///< Get the address space containing \b this Range
    uintb getFirst(void) const {
        return first;
    } ///< Get the offset of the first byte in \b this Range
    uintb getLast(void) const {
        return last;
    } ///< Get the offset of the last byte in \b this Range
    Address getFirstAddr(void) const {
        return Address(spc, first);
    } ///< Get the address of the first byte
    Address getLastAddr(void) const {
        return Address(spc, last);
    } ///< Get the address of the last byte
    Address getLastAddrOpen(const AddrSpaceManager* manage) const; ///< Get address of first byte after \b this
    bool contains(const Address& addr) const;                      ///< Determine if the address is in \b this Range

    /// \brief Sorting operator for Ranges
    ///
    /// Compare based on address space, then the starting offset
    /// \param op2 is the Range to compare with \b this
    /// \return \b true if \b this comes before op2
    bool operator<(const Range& op2) const {
        if (spc->getIndex() != op2.spc->getIndex())
            return (spc->getIndex() < op2.spc->getIndex());
        return (first < op2.first);
    }
    void printBounds(ostream& s) const;          ///< Print \b this Range to a stream
    void encode(Encoder& encoder) const;         ///< Encode \b this Range to a stream
    void decode(Decoder& decoder);               ///< Restore \b this from a stream
    void decodeFromAttributes(Decoder& decoder); ///< Read \b from attributes on another tag
};

/// \brief A partially parsed description of a Range
///
/// Class that allows \<range> tags to be parsed, when the address space doesn't yet exist
class RangeProperties {
    friend class Range;
    string spaceName; ///< Name of the address space containing the range
    uintb first;      ///< Offset of first byte in the Range
    uintb last;       ///< Offset of last byte in the Range
    bool isRegister;  ///< Range is specified a  register name
    bool seenLast;    ///< End of the range is actively specified
public:
    RangeProperties(void) {
        first = 0;
        last = 0;
        isRegister = false;
        seenLast = false;
    }
    void decode(Decoder& decoder); ///< Decode \b this from a stream
};

/// \brief A disjoint set of Ranges, possibly across multiple address spaces
///
/// This is a container for addresses. It maintains a disjoint list of Ranges
/// that cover all the addresses in the container.  Ranges can be inserted
/// and removed, but overlapping/adjacent ranges will get merged.
class RangeList {
    set<Range> tree; ///< The sorted list of Range objects
public:
    RangeList(const RangeList& op2) {
        tree = op2.tree;
    } ///< Copy constructor
    RangeList(void) {} ///< Construct an empty container
    void clear(void) {
        tree.clear();
    } ///< Clear \b this container to empty
    bool empty(void) const {
        return tree.empty();
    } ///< Return \b true if \b this is empty
    set<Range>::const_iterator begin(void) const {
        return tree.begin();
    } ///< Get iterator to beginning Range
    set<Range>::const_iterator end(void) const {
        return tree.end();
    } ///< Get iterator to ending Range
    int4 numRanges(void) const {
        return tree.size();
    } ///< Return the number of Range objects in container
    const Range* getFirstRange(void) const;                        ///< Get the first Range
    const Range* getLastRange(void) const;                         ///< Get the last Range
    const Range* getLastSignedRange(AddrSpace* spaceid) const;     ///< Get the last Range viewing offsets as signed
    const Range* getRange(AddrSpace* spaceid, uintb offset) const; ///< Get Range containing the given byte
    const Range* getNearestRange(AddrSpace* spaceid,
                                 uintb offset) const;          ///< Get the nearest Range to the given byte
    void insertRange(AddrSpace* spc, uintb first, uintb last); ///< Insert a range of addresses
    void insertRange(const Range& rng) {
        insertRange(rng.getSpace(), rng.getFirst(), rng.getLast());
    } ///< Insert a range
    void removeRange(AddrSpace* spc, uintb first, uintb last); ///< Remove a range of addresses
    void removeRange(const Range& rng) {
        removeRange(rng.getSpace(), rng.getFirst(), rng.getLast());
    } ///< Remove a range
    void merge(const RangeList& op2);                    ///< Merge another RangeList into \b this
    bool inRange(const Address& addr, uintb size) const; ///< Check containment an address range
    bool inRange(const Range& rng) const;                ///< Check containment of given range
    uintb longestFit(const Address& addr,
                     uintb maxsize) const; ///< Find size of biggest Range containing given address
    void printBounds(ostream& s) const;    ///< Print a description of \b this RangeList to stream
    void encode(Encoder& encoder) const;   ///< Encode \b this RangeList to a stream
    void decode(Decoder& decoder);         ///< Decode \b this RangeList from a \<rangelist> element
};

/// \brief An endian aware range of bits contained in a contiguous set of bytes
class BitRange {
public:
    int4 byteOffset;  ///< Byte offset of the region containing the range
    int4 byteSize;    ///< Size of the region in bytes
    int4 leastSigBit; ///< Least significant bit of the bit-range within its region
    int4 numBits;     ///< Number of bits in the range
    bool isBigEndian; ///< Is the underlying encoding big endian
    BitRange(void) {
        byteOffset = -1;
        byteSize = -1;
        leastSigBit = -1;
        numBits = -1;
        isBigEndian = false;
    } ///< Construct \e undefined range
    BitRange(int4 bOff, int4 bSize, bool bigEndian) {
        byteOffset = bOff;
        byteSize = bSize;
        leastSigBit = 0;
        numBits = bSize * 8;
        isBigEndian = bigEndian;
    } ///< Construct byte range
    BitRange(const BitRange& op2, int4 off, int4 sz); ///< Constructor, copy range into new container
    BitRange(int4 bOff, int4 bSize, int4 least, int4 num, bool bigEndian) {
        byteOffset = bOff;
        byteSize = bSize;
        leastSigBit = least;
        numBits = num;
        isBigEndian = bigEndian;
    } ///< Constructor
    bool empty(void) const {
        return (numBits <= 0);
    } ///< Return \b true if \b this is an empty bit range (zero bits)
    int4 compare(const BitRange& op2) const; ///< Compare \b this with another as containers
    int4 translateLSB(
        const BitRange& op2) const; ///< Translate the \b leastSigBit of the given range into \b this reference frame
    int4 overlapTest(const BitRange& op2) const; ///< Characterize the type of overlap between \b this and another range
    void intersection(const BitRange& op2); ///< Replace \b this with the intersection of \b this with another BitRange
    void intersectMask(uintb mask);         ///< Restrict \b this with a mask that lines up with the container
    void shift(int4 leftShiftAmount);       ///< Replace \b this with the shifted range
    void truncateMostSigBytes(int4 num);    ///< Truncate the most significant bytes in the byte container
    void truncateLeastSigBytes(int4 num);   ///< Truncate the least significant bytes in the byte container
    void extendBytes(int4 num);             ///< Add most significant bytes to the container
    uintb getMask(void) const;              ///< Get mask representing \b this range
    bool isByteRange(void) const;           ///< Return \b true if \b this bit range is also a byte range
    bool isMostSignificant(
        void) const; ///< Return \b true if the bit range occupies the most significant bits of the container
    void minimizeContainer(void); ///< Shrink the container to fit the bit range
    void expandToMost(void);      ///< Expand the bitrange until it includes the most significant bits of the container
};

/// Precalculated masks indexed by size
extern uintb decompiler_uintbmasks[];

// Inline functions

/// An invalid address is possible in some circumstances.
/// This deliberately constructs an invalid address
inline Address::Address(void) {
    base = (AddrSpace*)0;
}

/// This is the basic Address constructor
/// \param id is the space containing the address
/// \param off is the offset of the address
inline Address::Address(AddrSpace* id, uintb off) {
    base = id;
    offset = off;
}

/// This is a standard copy constructor, copying the
/// address space and the offset
/// \param op2 is the Address to copy
inline Address::Address(const Address& op2) {
    base = op2.base;
    offset = op2.offset;
}

/// Determine if this is an invalid address. This only
/// detects \e deliberate invalid addresses.
/// \return \b true if the address is invalid
inline bool Address::isInvalid(void) const {
    return (base == (AddrSpace*)0);
}

/// Get the number of bytes needed to encode the \e offset
/// for this address.
/// \return the number of bytes in the encoding
inline int4 Address::getAddrSize(void) const {
    return base->getAddrSize();
}

/// Determine if data stored at this address is big endian encoded.
/// \return \b true if the address is big endian
inline bool Address::isBigEndian(void) const {
    return base->isBigEndian();
}

/// Write a short-hand or debug version of this address to a
/// stream.
/// \param s is the stream being written
inline void Address::printRaw(ostream& s) const {
    if (base == (AddrSpace*)0) {
        s << "invalid_addr";
        return;
    }
    base->printRaw(s, offset);
}

/// Convert a string into an address. The string format can be
/// tailored for the particular address space.
/// \param s is the string to parse
/// \return any size associated with the parsed string
inline int4 Address::read(const string& s) {
    int4 sz;
    offset = base->read(s, sz);
    return sz;
}

/// Get the address space associated with this address.
/// \return the AddressSpace pointer, or \b NULL if invalid
inline AddrSpace* Address::getSpace(void) const {
    return base;
}

/// Get the offset of the address as an integer.
/// \return the offset integer
inline uintb Address::getOffset(void) const {
    return offset;
}

/// Each address has a shortcut character associated with it
/// for use with the read and printRaw methods.
/// \return the shortcut char
inline char Address::getShortcut(void) const {
    return base->getShortcut();
}

/// This is a standard assignment operator, copying the
/// address space pointer and the offset
/// \param op2 is the Address being assigned
/// \return a reference to altered address
inline Address& Address::operator=(const Address& op2)

{
    base = op2.base;
    offset = op2.offset;
    return *this;
}

/// Check if two addresses are equal. I.e. if their address
/// space and offset are the same.
/// \param op2 is the address to compare to \e this
/// \return \b true if the addresses are the same
inline bool Address::operator==(const Address& op2) const {
    return ((base == op2.base) && (offset == op2.offset));
}

/// Check if two addresses are not equal.  I.e. if either their
/// address space or offset are different.
/// \param op2 is the address to compare to \e this
/// \return \b true if the addresses are different
inline bool Address::operator!=(const Address& op2) const {
    return !(*this == op2);
}

/// Do an ordering comparison of two addresses.  Addresses are
/// sorted first on space, then on offset.  So two addresses in
/// the same space compare naturally based on their offset, but
/// addresses in different spaces also compare. Different spaces
/// are ordered by their index.
/// \param op2 is the address to compare to
/// \return \b true if \e this comes before \e op2
inline bool Address::operator<(const Address& op2) const {
    if (base != op2.base) {
        if (base == (AddrSpace*)0) {
            return true;
        } else if (base == (AddrSpace*)~((uintp)0)) {
            return false;
        } else if (op2.base == (AddrSpace*)0) {
            return false;
        } else if (op2.base == (AddrSpace*)~((uintp)0)) {
            return true;
        }
        return (base->getIndex() < op2.base->getIndex());
    }
    if (offset != op2.offset)
        return (offset < op2.offset);
    return false;
}

/// Do an ordering comparison of two addresses.
/// \param op2 is the address to compare to
/// \return \b true if \e this comes before or is equal to \e op2
inline bool Address::operator<=(const Address& op2) const {
    if (base != op2.base) {
        if (base == (AddrSpace*)0) {
            return true;
        } else if (base == (AddrSpace*)~((uintp)0)) {
            return false;
        } else if (op2.base == (AddrSpace*)0) {
            return false;
        } else if (op2.base == (AddrSpace*)~((uintp)0)) {
            return true;
        }
        return (base->getIndex() < op2.base->getIndex());
    }
    if (offset != op2.offset)
        return (offset < op2.offset);
    return true;
}

/// Add an integer value to the offset portion of the address.
/// The addition takes into account the \e size of the address
/// space, and the Address will wrap around if necessary.
/// \param off is the number to add to the offset
/// \return the new incremented address
inline Address Address::operator+(int8 off) const {
    return Address(base, base->wrapOffset(offset + off));
}

/// Subtract an integer value from the offset portion of the
/// address.  The subtraction takes into account the \e size of
/// the address space, and the Address will wrap around if
/// necessary.
/// \param off is the number to subtract from the offset
/// \return the new decremented address
inline Address Address::operator-(int8 off) const {
    return Address(base, base->wrapOffset(offset - off));
}

/// If the range starting at \b this address and extending for \b size bytes, encompasses bytes beyond
/// the edge of the address space (or wraps), then return \b false.
/// \param size is the number of bytes in the range (must be non-zero)
/// \return \b true if the range is properly contained in the address space
inline bool Address::isValidRange(uint8 size) const {
    return (size - 1) <= (base->getHighest() - offset);
}

/// This method is equivalent to Address::overlap, but a range in the \e join space can be
/// considered overlapped with its constituent pieces.
/// If \e this + \e skip falls in the range, \e op to \e op + \e size, then a non-negative integer is
/// returned indicating where in the interval it falls. Otherwise -1 is returned.
/// \param skip is an adjust to \e this address
/// \param op is the start of the range to check
/// \param size is the size of the range
/// \return an integer indicating how overlap occurs
inline int4 Address::overlapJoin(int4 skip, const Address& op, int4 size) const

{
    return op.getSpace()->overlapJoin(op.getOffset(), size, base, offset, skip);
}

/// Determine if this address is from the \e constant \e space.
/// All constant values are represented as an offset into
/// the \e constant \e space.
/// \return \b true if this address represents a constant
inline bool Address::isConstant(void) const {
    return (base->getType() == IPTR_CONSTANT);
}

/// Determine if this address represents a set of joined memory locations.
/// \return \b true if this address represents a join
inline bool Address::isJoin(void) const {
    return (base->getType() == IPTR_JOIN);
}

/// Save an \<addr\> element corresponding to this address to a
/// stream.  The exact format is determined by the address space,
/// but this generally has a \e space and an \e offset attribute.
/// \param encoder is the stream encoder
inline void Address::encode(Encoder& encoder) const {
    encoder.openElement(ELEM_ADDR);
    if (base != (AddrSpace*)0)
        base->encodeAttributes(encoder, offset);
    encoder.closeElement(ELEM_ADDR);
}

/// Encode an \<addr> element corresponding to this address to a
/// stream.  The tag will also include an extra \e size attribute
/// so that it can describe an entire memory range.
/// \param encoder is the stream encoder
/// \param size is the number of bytes in the range
inline void Address::encode(Encoder& encoder, int4 size) const {
    encoder.openElement(ELEM_ADDR);
    if (base != (AddrSpace*)0)
        base->encodeAttributes(encoder, offset, size);
    encoder.closeElement(ELEM_ADDR);
}

/// \param addr is the Address to test for containment
/// \return \b true if addr is in \b this Range
inline bool Range::contains(const Address& addr) const {
    if (spc != addr.getSpace())
        return false;
    if (first > addr.getOffset())
        return false;
    if (last < addr.getOffset())
        return false;
    return true;
}

/// \param size is the desired size in bytes
/// \return a value appropriate for masking off the first \e size bytes
inline uintb calc_mask(int4 size) {
    return decompiler_uintbmasks[((uint4)size) < 8 ? size : 8];
}

/// \param size of the integer in bytes
/// \return largest unsigned integer value for given size
inline uintb calc_uint_max(int4 size) {
    return calc_mask(size);
}

/// \param size of the integer in bytes
/// \return largest signed integer value for given size
inline uintb calc_int_max(int4 size) {
    return calc_mask(size) >> 1;
}

/// \param size of the integer in bytes
/// \return smallest signed integer value for given size
inline uintb calc_int_min(int4 size) {
    return (uintb)1 << (size * 8 - 1);
}

/// Perform a CPUI_INT_RIGHT on the given val
/// \param val is the value to shift
/// \param sa is the number of bits to shift
/// \return the shifted value
inline uintb pcode_right(uintb val, int4 sa) {
    if (sa >= 8 * sizeof(uintb))
        return 0;
    return val >> sa;
}

/// Perform a CPUI_INT_LEFT on the given val
/// \param val is the value to shift
/// \param sa is the number of bits to shift
/// \return the shifted value
inline uintb pcode_left(uintb val, int4 sa) {
    if (sa >= 8 * sizeof(uintb))
        return 0;
    return val << sa;
}

/// \brief Calculate smallest mask that covers the given value
///
/// Calculcate a mask that covers either the least significant byte, uint2, uint4, or uint8,
/// whatever is smallest.
/// \param val is the given value
/// \return the minimal mask
inline uintb minimalmask(uintb val)

{
    if (val > 0xffffffff)
        return ~((uintb)0);
    if (val > 0xffff)
        return 0xffffffff;
    if (val > 0xff)
        return 0xffff;
    return 0xff;
}

/// \brief Sign extend above given bit
///
/// Sign extend \b val starting at \b bit
/// \param val is the value to be sign-extended
/// \param bit is the index of the bit to extend from (0=least significant bit)
/// \return the sign extended value
inline intb sign_extend(intb val, int4 bit)

{
    int4 sa = 8 * sizeof(intb) - (bit + 1);
    val = (val << sa) >> sa;
    return val;
}

/// \brief Clear all bits above given bit
///
/// Zero extend \b val starting at \b bit
/// \param val is the value to be zero extended
/// \param bit is the index of the bit to extend from (0=least significant bit)
/// \return the extended value
inline intb zero_extend(intb val, int4 bit)

{
    int4 sa = sizeof(intb) * 8 - (bit + 1);
    return (intb)(((uintb)val << sa) >> sa);
}

extern bool signbit_negative(uintb val, int4 size);            ///< Return true if the sign-bit is set
extern uintb calc_mask(int4 size);                             ///< Calculate a mask for a given byte size
extern uintb uintb_negate(uintb in, int4 size);                ///< Negate the \e sized value
extern uintb sign_extend(uintb in, int4 sizein, int4 sizeout); ///< Sign-extend a value between two byte sizes
extern uintb extend_signbit(uintb val, int4 numbits,
                            int4 size); ///< Extend a signed value of given number of bits to a full integer

extern void byte_swap(intb& val, int4 size); ///< Swap bytes in the given value

extern uintb byte_swap(uintb val, int4 size); ///< Return the given value with bytes swapped
extern int4 leastsigbit_set(uintb val);       ///< Return index of least significant bit set in given value
extern int4 mostsigbit_set(uintb val);        ///< Return index of most significant bit set in given value
extern int4 popcount(uintb val);              ///< Return the number of one bits in the given value
extern int4 count_leading_zeros(uintb val);   ///< Return the number of leading zero bits in the given value

extern uintb coveringmask(uintb val);            ///< Return a mask that \e covers the given value
extern int4 bit_transitions(uintb val, int4 sz); ///< Calculate the number of bit transitions in the sized value

#endif

} // namespace ghidra
