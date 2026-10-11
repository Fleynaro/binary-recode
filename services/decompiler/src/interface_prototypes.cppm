// Native decompiler prototypes interface declarations and implementations.
export module recode.decompiler:prototypes;
import std;
import :foundation;
import :serialization;
import :address;
import :pcode;
import :memory;
import :datatypes;
import :rendering;
import :dataflow;

export namespace ghidra {
// Converted declaration source: modelrules_interface.cppm

struct ParameterPieces;
class ParamListStandard;
class ParamEntry;
class ParamActive;

extern AttributeId ATTRIB_SIZES;          ///< Marshaling attribute "sizes"
extern AttributeId ATTRIB_MAX_PRIMITIVES; ///< Marshaling attribute "maxprimitives"
extern AttributeId ATTRIB_REVERSESIGNIF;  ///< Marshaling attribute "reversesignif"
extern AttributeId ATTRIB_MATCHSIZE;      ///< Marshaling attribute "matchsize"
extern AttributeId ATTRIB_AFTER_BYTES;    ///< Marshaling attribute "afterbytes"
extern AttributeId ATTRIB_AFTER_STORAGE;  ///< Marshaling attribute "afterstorage"
extern AttributeId ATTRIB_FILL_ALTERNATE; ///< Marshalling attribute "fillalternate"

extern ElementId ELEM_DATATYPE;           ///< Marshaling element \<datatype>
extern ElementId ELEM_CONSUME;            ///< Marshaling element \<consume>
extern ElementId ELEM_CONSUME_EXTRA;      ///< Marshaling element \<consume_extra>
extern ElementId ELEM_CONVERT_TO_PTR;     ///< Marshaling element \<convert_to_ptr>
extern ElementId ELEM_GOTO_STACK;         ///< Marshaling element \<goto_stack>
extern ElementId ELEM_JOIN;               ///< Marshaling element \<join>
extern ElementId ELEM_DATATYPE_AT;        ///< Marshaling element \<datatype_at>
extern ElementId ELEM_POSITION;           ///< Marshaling element \<position>
extern ElementId ELEM_VARARGS;            ///< Marshaling element \<varargs>
extern ElementId ELEM_HIDDEN_RETURN;      ///< Marshaling element \<hidden_return>
extern ElementId ELEM_JOIN_PER_PRIMITIVE; ///< Marshaling element \<join_per_primitive>
extern ElementId ELEM_JOIN_DUAL_CLASS;    ///< Marshaling element \<join_dual_class>
extern ElementId ELEM_EXTRA_STACK;        ///< Marshaling element \<extra_stack>
extern ElementId ELEM_CONSUME_REMAINING;  ///< Marshaling element \<consume_remaining>

/// \brief Class for extracting primitive elements of a data-type
///
/// This recursively collects the formal \e primitive data-types of a composite data-type,
/// laying them out with their offsets in an array.  Other boolean properties are collected.
class PrimitiveExtractor {
    enum {
        unknown_element = 1, ///< Contains at least one TYPE_UNKNOWN primitive
        unaligned = 2,       ///< At least one primitive is not properly aligned
        extra_space = 4,     ///< Data-type contains empty space not attributable to alignment padding
        invalid = 8,         ///< Data-type exceeded maximum or contained illegal elements
        union_invalid = 16   ///< Unions are treated as an illegal element
    };

public:
    /// \brief A primitive data-type and its offset within the containing data-type
    class Primitive {
    public:
        Datatype* dt; ///< Primitive data-type
        int4 offset;  ///< Offset within container
        Primitive(Datatype* d, int4 off) {
            dt = d;
            offset = off;
        } ///< Constructor
    };

private:
    vector<Primitive> primitives; ///< List of extracted primitives
    uint4 flags;                  ///< Boolean properties of the data-type
    int4 checkOverlap(vector<Primitive>& res, vector<Primitive>& small, int4 point, Primitive& big);
    bool commonRefinement(vector<Primitive>& first, vector<Primitive>& second);
    bool handleUnion(TypeUnion* dt, int4 max, int4 offset); ///< Add primitives representing a union data-type
    bool extract(Datatype* dt, int4 max, int4 offset);      ///< Extract list of primitives from given data-type
public:
    PrimitiveExtractor(Datatype* dt, bool unionIllegal, int4 offset, int4 max); ///< Constructor
    int4 size(void) const {
        return primitives.size();
    } ///< Return the number of primitives extracted
    const Primitive& get(int4 i) const {
        return primitives[i];
    } ///< Get a particular primitive
    bool isValid(void) const {
        return (flags & invalid) == 0;
    } ///< Return \b true if primitives were successfully extracted
    bool containsUnknown(void) const {
        return (flags & unknown_element) != 0;
    } ///< Are there \b unknown elements
    bool isAligned(void) const {
        return (flags & unaligned) == 0;
    } ///< Are all elements aligned
    bool containsHoles(void) const {
        return (flags & extra_space) != 0;
    } ///< Is there empty space that is not padding
};

/// \brief A filter selecting a specific class of data-type
///
/// An instance is configured via the decode() method, then a test of whether
/// a data-type belongs to its class can be performed by calling the filter() method.
class DatatypeFilter {
public:
    virtual ~DatatypeFilter(void) {} ///< Destructor

    /// \brief Make a copy of \b this filter
    ///
    /// \return the newly allocated copy
    virtual DatatypeFilter* clone(void) const = 0;

    /// \brief Test whether the given data-type belongs to \b this filter's data-type class
    ///
    /// \param dt is the given data-type to test
    /// \return \b true if the data-type is in the class, \b false otherwise
    virtual bool filter(Datatype* dt) const = 0;

    /// \brief Configure details of the data-type class being filtered from the given stream
    ///
    /// \param decoder is the given stream decoder
    virtual void decode(Decoder& decoder) = 0;

    static DatatypeFilter* decodeFilter(Decoder& decoder); ///< Instantiate a filter from the given stream
};

/// \brief A base class for data-type filters that tests for either a range or an enumerated list of sizes
///
/// Any filter that inherits from \b this, can use ATTRIB_MINSIZE, ATTRIB_MAXSIZE, or ATTRIB_SIZES
/// to place bounds on the possible sizes of data-types.  The bounds are enforced
/// by calling filterOnSize() within the inheriting classes filter() method.
class SizeRestrictedFilter : public DatatypeFilter {
protected:
    int4 minSize;                             ///< Minimum size of the data-type in bytes
    int4 maxSize;                             ///< Maximum size of the data-type in bytes
    set<int4> sizes;                          ///< An enumerated list of sizes (if not empty)
    void initFromSizeList(const string& str); ///< Initialize filter from enumerated list of sizes
public:
    SizeRestrictedFilter(void) {
        minSize = 0;
        maxSize = 0;
    } ///< Constructor for use with decode()
    SizeRestrictedFilter(int4 min, int4 max);              ///< Constructor
    SizeRestrictedFilter(const SizeRestrictedFilter& op2); ///< Copy constructor
    bool filterOnSize(Datatype* dt) const;                 ///< Enforce any size bounds on a given data-type
    virtual DatatypeFilter* clone(void) const {
        return new SizeRestrictedFilter(*this);
    }
    virtual bool filter(Datatype* dt) const {
        return filterOnSize(dt);
    }
    virtual void decode(Decoder& decoder);
};

/// \brief Filter on a single meta data-type
///
/// Filters on TYPE_STRUCT or TYPE_FLOAT etc.  Additional filtering on size of the data-type can be configured.
class MetaTypeFilter : public SizeRestrictedFilter {
protected:
    type_metatype metaType; ///< The meta-type this filter lets through
public:
    MetaTypeFilter(type_metatype meta);                     ///< Constructor for use with decode()
    MetaTypeFilter(type_metatype meta, int4 min, int4 max); ///< Constructor
    MetaTypeFilter(const MetaTypeFilter& op2);              ///< Copy constructor
    virtual DatatypeFilter* clone(void) const {
        return new MetaTypeFilter(*this);
    }
    virtual bool filter(Datatype* dt) const;
};

/// \brief Filter on a homogeneous aggregate data-type
///
/// All primitive data-types must be the same.
class HomogeneousAggregate : public SizeRestrictedFilter {
    type_metatype metaType; ///< The expected meta-type
    int4 maxPrimitives;     ///< Maximum number of primitives in the aggregate
public:
    HomogeneousAggregate(type_metatype meta); ///< Constructor for use with decode()
    HomogeneousAggregate(type_metatype meta, int4 maxPrim, int4 minSize, int4 maxSize); ///< Constructor
    HomogeneousAggregate(const HomogeneousAggregate& op2);                              ///< Copy constructor
    virtual DatatypeFilter* clone(void) const {
        return new HomogeneousAggregate(*this);
    }
    virtual bool filter(Datatype* dt) const;
    virtual void decode(Decoder& decoder);
};

/// \brief A filter on some aspect of a specific function prototype
///
/// An instance is configured via the decode() method, then a test of whether
/// a function prototype meets its criteria can be performed by calling its filter() method.
class QualifierFilter {
public:
    virtual ~QualifierFilter(void) {} ///< Destructor

    /// \brief Make a copy of \b this qualifier
    ///
    /// \return the newly allocated copy
    virtual QualifierFilter* clone(void) const = 0;

    /// \brief Test whether the given function prototype meets \b this filter's criteria
    ///
    /// \param proto is the high-level description of the function prototype to test
    /// \param pos is the position of a specific output (pos=-1) or input (pos >=0) in context
    /// \return \b true if the prototype meets the criteria, \b false otherwise
    virtual bool filter(const PrototypePieces& proto, int4 pos) const = 0;

    /// \brief Configure details of the criteria being filtered from the given stream
    ///
    /// \param decoder is the given stream decoder
    virtual void decode(Decoder& decoder) {}
    static QualifierFilter* decodeFilter(Decoder& decoder); ///< Try to instantiate a qualifier filter
};

/// \brief Logically AND multiple QualifierFilters together into a single filter
///
/// An instances contains some number of other arbitrary filters.  In order for \b this filter to
/// pass, all these contained filters must pass.
class AndFilter : public QualifierFilter {
    vector<QualifierFilter*> subQualifiers; ///< Filters being logically ANDed together
public:
    AndFilter(vector<QualifierFilter*> filters); ///< Construct from array of filters
    virtual ~AndFilter(void);
    virtual QualifierFilter* clone(void) const;
    virtual bool filter(const PrototypePieces& proto, int4 pos) const;
    virtual void decode(Decoder& decoder) {}
};

/// \brief A filter that selects a range of function parameters that are considered optional.
///
/// If the underlying function prototype is considered to take variable arguments, the first
/// n parameters (as determined by PrototypePieces.firstVarArgSlot) are considered non-optional.
///\e  If additional data-types are provided beyond the initial \e n, these are considered optional.
/// By default this filter matches on any parameter in a prototype with variable arguments.
/// Optionally, it can filter on a range of parameters that are specified relative to the
/// first variable argument.
///   - \<varargs first="0"/>   - matches optional arguments but not non-optional ones.
///   - \<varargs first="0" last="0"/>  -  matches the first optional argument.
///   - \<varargs first="-1"/> - matches the last non-optional argument and all optional ones.
class VarargsFilter : public QualifierFilter {
    int4 firstPos; ///< Start of range to match (offset relative to first variable arg)
    int4 lastPos;  ///< End of range to match
public:
    VarargsFilter(void) {
        firstPos = 0x80000000;
        lastPos = 0x7fffffff;
    } ///< Constructor for use with decode
    VarargsFilter(int4 first, int4 last) {
        firstPos = first;
        lastPos = last;
    } ///< Constructor
    virtual QualifierFilter* clone(void) const {
        return new VarargsFilter(firstPos, lastPos);
    }
    virtual bool filter(const PrototypePieces& proto, int4 pos) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Filter that selects for a particular parameter position
///
/// This matches if the position of the current parameter being assigned, within the data-type
/// list, matches the \b position attribute of \b this filter.
class PositionMatchFilter : public QualifierFilter {
    int4 position; ///< Parameter position being filtered for
public:
    PositionMatchFilter(int4 pos) {
        position = pos;
    } ///< Constructor
    virtual QualifierFilter* clone(void) const {
        return new PositionMatchFilter(position);
    }
    virtual bool filter(const PrototypePieces& proto, int4 pos) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Check if the function signature has a specific data-type in a specific position
/// This filter does not match against the data-type in the current position
/// being assigned, but against a parameter at a fixed position.
class DatatypeMatchFilter : public QualifierFilter {
    int4 position;              ///< The position of the data-type to check
    DatatypeFilter* typeFilter; ///< The data-type that must be at \b position
public:
    DatatypeMatchFilter(void) {
        position = -1;
        typeFilter = (DatatypeFilter*)0;
    } ///< Constructor for use with decode
    virtual ~DatatypeMatchFilter(void);
    virtual QualifierFilter* clone(void) const;
    virtual bool filter(const PrototypePieces& proto, int4 pos) const;
    virtual void decode(Decoder& decoder);
};
/// \brief An action that assigns an Address to a function prototype parameter
///
/// A request for the address of either \e return storage or an input parameter is made
/// through the assignAddress() method, which is given full information about the function prototype.
/// Details about how the action performs is configured through the decode() method.
class AssignAction {
public:
    enum {
        success,                  ///< Data-type is fully assigned
        fail,                     ///< Action could not be applied
        no_assignment,            ///< Do not assign storage for this parameter
        hiddenret_ptrparam,       ///< Hidden return pointer as first input parameter
        hiddenret_specialreg,     ///< Hidden return pointer in dedicated input register
        hiddenret_specialreg_void ///< Hidden return pointer, but no normal return
    };

protected:
    const ParamListStandard* resource; ///< Resources to which this action applies
    bool fillinOutputActive;           ///< If \b true, fillinOutputMap is active
public:
    AssignAction(const ParamListStandard* res) {
        resource = res;
        fillinOutputActive = false;
    } ///< Constructor

    bool canAffectFillinOutput(void) const {
        return fillinOutputActive;
    } ///< Return \b true if fillinOutputMap is active

    virtual ~AssignAction(void) {}

    /// \brief Make a copy of \b this action
    ///
    /// \param newResource is the new resource object that will own the clone
    /// \return the newly allocated copy
    virtual AssignAction* clone(const ParamListStandard* newResource) const = 0;

    /// \brief Assign an address and other meta-data for a specific parameter or for return storage in context
    ///
    /// The Address is assigned based on the data-type of the parameter, available register
    /// resources, and other details of the function prototype.  Consumed resources are marked.
    /// This method returns a response code:
    ///   - success            - indicating the Address was successfully assigned
    ///   - fail               - if the Address could not be assigned
    ///   - hiddenret_ptrparam - if an additional \e hidden \e return \e parameter is required
    ///
    /// \param dt is the data-type of the parameter or return value
    /// \param proto is the high-level description of the function prototype
    /// \param pos is the position of the parameter (pos>=0) or return storage (pos=-1)
    /// \param tlist is a data-type factory for (possibly) transforming the data-type
    /// \param status is the resource consumption array
    /// \param res will hold the resulting description of the parameter
    /// \return the response code
    virtual uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist,
                                vector<int4>& status, ParameterPieces& res) const = 0;

    /// \brief Test if \b this action could produce return value storage matching the given set of trials
    ///
    /// If there is a return value data-type that could be assigned storage matching the trials by \b this action,
    /// return \b true.  The trials have their matching ParamEntry and offset already set and are already sorted.
    /// \param active is the given set of trials
    /// \return \b true if the trials could form a valid return value
    virtual bool fillinOutputMap(ParamActive* active) const;

    /// \brief Configure any details of how \b this action should behave from the stream
    ///
    /// \param decoder is the given stream decoder
    virtual void decode(Decoder& decoder) = 0;
    static AssignAction* decodeAction(Decoder& decoder, const ParamListStandard* res);
    static AssignAction* decodePrecondition(Decoder& decoder, const ParamListStandard* res);
    static AssignAction* decodeSideeffect(Decoder& decoder, const ParamListStandard* res);
    static void justifyPieces(vector<VarnodeData>& pieces, int4 offset, bool isBigEndian, bool consumeMostSig,
                              bool justifyRight);
};

/// \brief Action assigning a parameter Address from the next available stack location
class GotoStack : public AssignAction {
    const ParamEntry* stackEntry; ///< Parameter Entry corresponding to the stack
    void initializeEntry(void);   ///< Find stack entry in resource list
public:
    GotoStack(const ParamListStandard* res, int4 val); ///< Constructor for use with decode
    GotoStack(const ParamListStandard* res);           ///< Constructor
    virtual AssignAction* clone(const ParamListStandard* newResource) const {
        return new GotoStack(newResource);
    }
    virtual uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist,
                                vector<int4>& status, ParameterPieces& res) const;
    virtual bool fillinOutputMap(ParamActive* active) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Action converting the parameter's data-type to a pointer, and assigning storage for the pointer
///
/// This assumes the data-type is stored elsewhere and only the pointer is passed as a parameter
class ConvertToPointer : public AssignAction {
    AddrSpace* space; ///< Address space used for pointer size
public:
    ConvertToPointer(const ParamListStandard* res); ///< Constructor for use with decode()
    virtual AssignAction* clone(const ParamListStandard* newResource) const {
        return new ConvertToPointer(newResource);
    }
    virtual uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist,
                                vector<int4>& status, ParameterPieces& res) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Consume multiple registers to pass a data-type
///
/// Available registers are consumed until the data-type is covered, and an appropriate
/// \e join space address is assigned.  Registers can be consumed from a specific resource list.
/// Consumption can spill over onto the stack if desired.
class MultiSlotAssign : public AssignAction {
    type_class resourceType;         ///< Resource list from which to consume
    bool isBigEndian;                ///< True for big endian architectures
    bool consumeFromStack;           ///< True if resources should be consumed from the stack
    bool consumeMostSig;             ///< True if resources are consumed starting with most significant bytes
    bool enforceAlignment;           ///< True if register resources are discarded to match alignment
    bool justifyRight;               ///< True if initial bytes are padding for odd data-type sizes
    vector<const ParamEntry*> tiles; ///< List of registers that can be joined
    const ParamEntry* stackEntry;    ///< The stack resource
    void initializeEntries(void);    ///< Cache specific ParamEntry needed by the action
public:
    MultiSlotAssign(const ParamListStandard* res); ///< Constructor for use with decode
    MultiSlotAssign(type_class store, bool stack, bool mostSig, bool align, bool justRight,
                    const ParamListStandard* res); ///< Constructor
    virtual AssignAction* clone(const ParamListStandard* newResource) const {
        return new MultiSlotAssign(resourceType, consumeFromStack, consumeMostSig, enforceAlignment, justifyRight,
                                   newResource);
    }
    virtual uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist,
                                vector<int4>& status, ParameterPieces& res) const;
    virtual bool fillinOutputMap(ParamActive* active) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Consume a register per primitive member of an aggregate data-type
///
/// The data-type is split up into its underlying primitive elements, and each one
/// is assigned a register from the specific resource list.  There must be no padding between
/// elements.  No packing of elements into a single register occurs.
class MultiMemberAssign : public AssignAction {
    type_class resourceType; ///< Resource list from which to consume
    bool consumeFromStack;   ///< True if resources should be consumed from the stack
    bool consumeMostSig;     ///< True if resources are consumed starting with most significant bytes
public:
    MultiMemberAssign(type_class store, bool stack, bool mostSig, const ParamListStandard* res); ///< Constructor
    virtual AssignAction* clone(const ParamListStandard* newResource) const {
        return new MultiMemberAssign(resourceType, consumeFromStack, consumeMostSig, newResource);
    }
    virtual uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist,
                                vector<int4>& status, ParameterPieces& res) const;
    virtual bool fillinOutputMap(ParamActive* active) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Consume multiple registers from different storage classes to pass a data-type
///
/// This action is for calling conventions that can use both floating-point and general purpose registers
/// when assigning storage for a single composite data-type, such as the X86-64 System V ABI
class MultiSlotDualAssign : public AssignAction {
    type_class baseType;                 ///< Resource list from which to consume general tiles
    type_class altType;                  ///< Resource list from which to consume alternate tiles
    bool isBigEndian;                    ///< True for big endian architectures
    bool consumeFromStack;               ///< True if resources should be consumed from the stack
    bool consumeMostSig;                 ///< True if resources are consumed starting with most significant bytes
    bool justifyRight;                   ///< True if initial bytes are padding for odd data-type sizes
    bool fillAlternate;                  ///< True if a single primitive needs to fill an alternate tile
    int4 tileSize;                       ///< Number of bytes in a tile
    vector<const ParamEntry*> baseTiles; ///< General registers to be joined
    vector<const ParamEntry*> altTiles;  ///< Alternate registers to be joined
    const ParamEntry* stackEntry;        ///< The stack resource
    void initializeEntries(void);        ///< Cache specific ParamEntry needed by the action
    int4 getFirstUnused(int4 iter, const vector<const ParamEntry*>& tiles, vector<int4>& status) const;
    int4 getTileClass(const PrimitiveExtractor& primitives, int4 off, int4& index) const;

public:
    MultiSlotDualAssign(const ParamListStandard* res); ///< Constructor for use with decode
    MultiSlotDualAssign(type_class baseStore, type_class altStore, bool stack, bool mostSig, bool justRight,
                        bool fillAlt, const ParamListStandard* res); ///< Constructor
    virtual AssignAction* clone(const ParamListStandard* newResource) const {
        return new MultiSlotDualAssign(baseType, altType, consumeFromStack, consumeMostSig, justifyRight, fillAlternate,
                                       newResource);
    }
    virtual uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist,
                                vector<int4>& status, ParameterPieces& res) const;
    virtual bool fillinOutputMap(ParamActive* active) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Consume a parameter from a specific resource list
///
/// Normally the resource list is determined by the parameter data-type, but this
/// action specifies an overriding resource list.  Assignment will \e not fall through to the stack.
class ConsumeAs : public AssignAction {
    type_class resourceType; ///< The resource list the parameter is consumed from
public:
    ConsumeAs(type_class store, const ParamListStandard* res); ///< Constructor
    virtual AssignAction* clone(const ParamListStandard* newResource) const {
        return new ConsumeAs(resourceType, newResource);
    }
    virtual uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist,
                                vector<int4>& status, ParameterPieces& res) const;
    virtual bool fillinOutputMap(ParamActive* active) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Allocate the return value as an input parameter
///
/// A pointer to where the return value is to be stored is passed in as an input parameter.
/// This action signals this by returning one of
///   - \b hiddenret_ptrparam         - indicating the pointer is allocated as a normal input parameter
///   - \b hiddenret_specialreg       - indicating the pointer is passed in a dedicated register
///   - \b hiddenret_specialreg_void
///
/// Usually, if a hidden return input is present, the normal register used for return
/// will also hold the pointer at the point(s) where the function returns.  A signal of
/// \b hiddenret_specialreg_void indicates the normal return register is not used to pass back
/// the pointer.
class HiddenReturnAssign : public AssignAction {
    uint4 retCode; ///< The specific signal to pass back
public:
    HiddenReturnAssign(const ParamListStandard* res, uint4 code); ///< Constructor
    virtual AssignAction* clone(const ParamListStandard* newResource) const {
        return new HiddenReturnAssign(newResource, retCode);
    }
    virtual uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist,
                                vector<int4>& status, ParameterPieces& res) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Consume additional registers from an alternate resource list
///
/// This action is a side-effect and doesn't assign an address for the current parameter.
/// The resource list, \b resourceType, is specified. If the side-effect is triggered,
/// register resources from this list are consumed.  If \b matchSize is true (the default),
/// registers are consumed, until the number of bytes in the data-type is reached.  Otherwise,
/// only a single register is consumed. If all registers are already consumed, no action is taken.
class ConsumeExtra : public AssignAction {
    type_class resourceType;         ///< The other resource list to consume from
    bool matchSize;                  ///< \b false, if side-effect only consumes a single register
    vector<const ParamEntry*> tiles; ///< List of registers that can be consumed
    void initializeEntries(void);    ///< Cache specific ParamEntry needed by the action
public:
    ConsumeExtra(const ParamListStandard* res);                               ///< Constructor for use with decode
    ConsumeExtra(type_class store, bool match, const ParamListStandard* res); ///< Constructor
    virtual AssignAction* clone(const ParamListStandard* newResource) const {
        return new ConsumeExtra(resourceType, matchSize, newResource);
    }
    virtual uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist,
                                vector<int4>& status, ParameterPieces& res) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Consume stack resources as a side-effect
///
/// This action is a side-effect and doesn't assign an address for the current parameter.
/// If the current parameter has been assigned a address that is not on the stack, this action consumes
/// stack resources as if the parameter were allocated to the stack.  If the current parameter was
/// already assigned a stack address, no additional action is taken.
class ExtraStack : public AssignAction {
    int4 afterBytes;              ///< Activate side effect after given number of bytes consumed
    type_class afterStorage;      ///< Activate side effect after given amount of this storage consumed
    const ParamEntry* stackEntry; ///< Parameter Entry corresponding to the stack
    void initializeEntry(void);   ///< Find stack entry in resource list
public:
    ExtraStack(const ParamListStandard* res);                                  ///< Constructor for use with decode
    ExtraStack(type_class storage, int4 offset, const ParamListStandard* res); ///< Constructor
    virtual AssignAction* clone(const ParamListStandard* newResource) const {
        return new ExtraStack(afterStorage, afterBytes, newResource);
    }
    virtual uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist,
                                vector<int4>& status, ParameterPieces& res) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Consume all the remaining registers from a given resource list
///
/// This action is a side-effect and doesn't assign an address for the current parameter.
/// The resource list, resourceType, is specified. If the side-effect is triggered, all register
/// resources from this list are consumed, until no registers remain. If all registers are already
/// consumed, no action is taken.
class ConsumeRemaining : public AssignAction {
    type_class resourceType;         ///< The other resource list to consume from
    vector<const ParamEntry*> tiles; ///< List of registers that can be consumed
    void initializeEntries(void);    ///< Cache specific ParamEntry needed by the action
public:
    ConsumeRemaining(const ParamListStandard* res);                   ///< Constructor for use with decode
    ConsumeRemaining(type_class store, const ParamListStandard* res); ///< Constructor
    virtual AssignAction* clone(const ParamListStandard* newResource) const {
        return new ConsumeRemaining(resourceType, newResource);
    }
    virtual uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist,
                                vector<int4>& status, ParameterPieces& res) const;
    virtual void decode(Decoder& decoder);
};

/// \brief A rule controlling how parameters are assigned addresses
///
/// Rules are applied to a parameter in the context of a full function prototype.
/// A rule applies only for a specific class of data-type associated with the parameter, as
/// determined by its DatatypeFilter, and may have other criteria limiting when it applies
/// (via QualifierFilter).
class ModelRule {
    DatatypeFilter* filter;              ///< Which data-types \b this rule applies to
    QualifierFilter* qualifier;          ///< Additional qualifiers for when the rule should apply (if non-null)
    AssignAction* assign;                ///< How the Address should be assigned
    vector<AssignAction*> preconditions; ///< Extra actions that happen before assignment, discarded on failure
    vector<AssignAction*> sideeffects;   ///< Extra actions that happen on success
public:
    ModelRule(void) {
        filter = (DatatypeFilter*)0;
        qualifier = (QualifierFilter*)0;
        assign = (AssignAction*)0;
    } ///< Constructor for use with decode
    ModelRule(const ModelRule& op2, const ParamListStandard* res); ///< Copy constructor
    ModelRule(const DatatypeFilter& typeFilter, const AssignAction& action,
              const ParamListStandard* res); ///< Construct from components
    ~ModelRule(void);                        ///< Destructor
    uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlist, vector<int4>& status,
                        ParameterPieces& res) const;
    bool fillinOutputMap(ParamActive* active) const; ///< Test and mark the trial(s) that can be valid return value
    bool canAffectFillinOutput(void) const;          ///< Return \b true if fillinOutputMap is active for \b this rule
    void decode(Decoder& decoder, const ParamListStandard* res); ///< Decode \b this rule from stream
};

/// If the assign action could produce the trials as return value storage, return \b true
/// \param active is the set of trials
/// \return \b true if the trials form a return value
inline bool ModelRule::fillinOutputMap(ParamActive* active) const {
    return assign->fillinOutputMap(active);
}

/// \return \b true if the assign action can affect fillinOutputMap()
inline bool ModelRule::canAffectFillinOutput(void) const {
    return assign->canAffectFillinOutput();
}

// Converted declaration source: fspec_interface.cppm

class ProtoModel;
class JoinRecord;

extern AttributeId ATTRIB_CUSTOM;               ///< Marshaling attribute "custom"
extern AttributeId ATTRIB_DOTDOTDOT;            ///< Marshaling attribute "dotdotdot"
extern AttributeId ATTRIB_EXTENSION;            ///< Marshaling attribute "extension"
extern AttributeId ATTRIB_HASTHIS;              ///< Marshaling attribute "hasthis"
extern AttributeId ATTRIB_INLINE;               ///< Marshaling attribute "inline"
extern AttributeId ATTRIB_KILLEDBYCALL;         ///< Marshaling attribute "killedbycall"
extern AttributeId ATTRIB_MAXSIZE;              ///< Marshaling attribute "maxsize"
extern AttributeId ATTRIB_MINSIZE;              ///< Marshaling attribute "minsize"
extern AttributeId ATTRIB_MODELLOCK;            ///< Marshaling attribute "modellock"
extern AttributeId ATTRIB_NORETURN;             ///< Marshaling attribute "noreturn"
extern AttributeId ATTRIB_POINTERMAX;           ///< Marshaling attribute "pointermax"
extern AttributeId ATTRIB_SEPARATEFLOAT;        ///< Marshaling attribute "separatefloat"
extern AttributeId ATTRIB_STACKSHIFT;           ///< Marshaling attribute "stackshift"
extern AttributeId ATTRIB_STRATEGY;             ///< Marshaling attribute "strategy"
extern AttributeId ATTRIB_THISBEFORERETPOINTER; ///< Marshaling attribute "thisbeforeretpointer"
extern AttributeId ATTRIB_VOIDLOCK;             ///< Marshaling attribute "voidlock"

extern ElementId ELEM_GROUP;            ///< Marshaling element \<group>
extern ElementId ELEM_INTERNALLIST;     ///< Marshaling element \<internallist>
extern ElementId ELEM_KILLEDBYCALL;     ///< Marshaling element \<killedbycall>
extern ElementId ELEM_LIKELYTRASH;      ///< Marshaling element \<likelytrash>
extern ElementId ELEM_LOCALRANGE;       ///< Marshaling element \<localrange>
extern ElementId ELEM_MODEL;            ///< Marshaling element \<model>
extern ElementId ELEM_PARAM;            ///< Marshaling element \<param>
extern ElementId ELEM_PARAMRANGE;       ///< Marshaling element \<paramrange>
extern ElementId ELEM_PENTRY;           ///< Marshaling element \<pentry>
extern ElementId ELEM_PROTOTYPE;        ///< Marshaling element \<prototype>
extern ElementId ELEM_RESOLVEPROTOTYPE; ///< Marshaling element \<resolveprototype>
extern ElementId ELEM_RETPARAM;         ///< Marshaling element \<retparam>
extern ElementId ELEM_RETURNSYM;        ///< Marshaling element \<returnsym>
extern ElementId ELEM_UNAFFECTED;       ///< Marshaling element \<unaffected>
extern ElementId ELEM_INTERNAL_STORAGE; ///< Marshaling element \<internal_storage>

/// \brief Exception thrown when a prototype can't be modeled properly
struct ParamUnassignedError : public LowlevelError {
    ParamUnassignedError(const string& s) : LowlevelError(s) {} ///< Constructor
};

/// \brief A contiguous range of memory that can be used to pass parameters
///
/// This range can be used to pass a single parameter (isExclusion() == \b true).  This
/// is intended to model a parameter passed in a register.  The logical value does not
/// have to fill the entire range.  The size in bytes can range from a minimum, getMinSize(),
/// to the whole range, getSize(). Justification and extension of the logical value within
/// the range can be specified.
///
/// Alternately the range can be used as a resource for multiple parameters
/// (isExclusion() == \b false).  In this case, the parameters are allocated sequentially
/// (usually) starting from the front of the range.  The amount of space consumed by each
/// parameter is dictated by an \e alignment setting in bytes.
///
/// A ParamEntry can be associated with a particular class of data-types. Usually:
///   - TYPE_UNKNOWN   for general purpose parameters
///   - TYPE_FLOAT     for dedicated floating-point registers
class ParamEntry {
public:
    enum {
        force_left_justify = 1, ///< Big endian values are left justified within their slot
        reverse_stack = 2,      ///< Slots (for \e non-exlusion entries) are allocated in reverse order
        smallsize_zext = 4,     ///< Assume values that are below the max \b size are zero extended into this container
        smallsize_sext = 8,     ///< Assume values that are below the max \b size are sign extended into this container
                                //    is_big_endian = 16,		///< Set if this value should be treated as big endian
        smallsize_inttype =
            0x20, ///< Assume values that are below the max \b size are sign OR zero extended based on integer type
        smallsize_floatext = 0x40, ///< Assume values smaller than max \b size are floating-point extended to full size
        extracheck_high = 0x80,    ///< Perform extra checks during parameter recovery on most sig portion of the double
        extracheck_low = 0x100, ///< Perform extra checks during parameter recovery on least sig portion of the double
        is_grouped = 0x200,     ///< This entry is grouped with other entries
        overlapping = 0x400,    ///< Overlaps an earlier entry (and doesn't consume additional resource slots)
        first_storage = 0x800   ///< Entry is first in its storage class
    };
    enum {
        no_containment,       ///< Range neither contains nor is contained by a ParamEntry
        contains_unjustified, ///< ParamEntry contains range, but the range does not cover the least significant
                              ///< bytes
        contains_justified,   ///< ParamEntry contains range, which covers the least significant bytes
        contained_by          ///< ParamEntry is contained by the range
    };

private:
    uint4 flags;           ///< Boolean properties of the parameter
    type_class type;       ///< Data-type storage class that this entry must match
    vector<int4> groupSet; ///< Group(s) \b this entry belongs to
    AddrSpace* spaceid;    ///< Address space containing the range
    uintb addressbase;     ///< Starting offset of the range
    int4 size;             ///< Size of the range in bytes
    int4 minsize;          ///< Minimum bytes allowed for the logical value
    int4 alignment;        ///< How much alignment (0 means only 1 logical value is allowed)
    int4 numslots;         ///< (Maximum) number of slots that can store separate parameters
    JoinRecord* joinrec;   ///< Non-null if this is logical variable from joined pieces
    static const ParamEntry* findEntryByStorage(const list<ParamEntry>& entryList, const VarnodeData& vn);
    void resolveFirst(list<ParamEntry>& curList);   ///< Mark if \b this is the first ParamEntry in its storage class
    void resolveJoin(list<ParamEntry>& curList);    ///< Make adjustments for a \e join ParamEntry
    void resolveOverlap(list<ParamEntry>& curList); ///< Make adjustments for ParamEntry that overlaps others

    /// \brief Is the logical value left-justified within its container
    bool isLeftJustified(void) const {
        return (((flags & force_left_justify) != 0) || (!spaceid->isBigEndian()));
    }

public:
    ParamEntry(int4 grp) {
        groupSet.push_back(grp);
    } ///< Constructor for use with decode
    int4 getGroup(void) const {
        return groupSet[0];
    } ///< Get the group id \b this belongs to
    const vector<int4>& getAllGroups(void) const {
        return groupSet;
    } ///< Get all group numbers \b this overlaps
    bool groupOverlap(const ParamEntry& op2) const; ///< Check if \b this and op2 occupy any of the same groups
    int4 getSize(void) const {
        return size;
    } ///< Get the size of the memory range in bytes.
    int4 getMinSize(void) const {
        return minsize;
    } ///< Get the minimum size of a logical value contained in \b this
    int4 getAlign(void) const {
        return alignment;
    } ///< Get the alignment of \b this entry
    JoinRecord* getJoinRecord(void) const {
        return joinrec;
    } ///< Get record describing joined pieces (or null if only 1 piece)
    type_class getType(void) const {
        return type;
    } ///< Get the data-type class associated with \b this
    bool isExclusion(void) const {
        return (alignment == 0);
    } ///< Return \b true if this holds a single parameter exclusively
    bool isReverseStack(void) const {
        return ((flags & reverse_stack) != 0);
    } ///< Return \b true if parameters are allocated in reverse order
    bool isGrouped(void) const {
        return ((flags & is_grouped) != 0);
    } ///< Return \b true if \b this is grouped with other entries
    bool isOverlap(void) const {
        return ((flags & overlapping) != 0);
    } ///< Return \b true if \b this overlaps another entry
    bool isFirstInClass(void) const {
        return ((flags & first_storage) != 0);
    } ///< Return \b true if \b this is the first entry in the storage class
    bool
    subsumesDefinition(const ParamEntry& op2) const; ///< Does \b this subsume the definition of the given ParamEntry
    bool containedBy(const Address& addr, int4 sz) const;      ///< Is this entry contained by the given range
    bool intersects(const Address& addr, int4 sz) const;       ///< Does \b this intersect the given range in some way
    int4 justifiedContain(const Address& addr, int4 sz) const; ///< Calculate endian aware containment
    bool getContainer(const Address& addr, int4 sz, VarnodeData& res) const;
    bool contains(const ParamEntry& op2) const; ///< Does \b this contain the given entry (as a subpiece)
    OpCode assumedExtension(const Address& addr, int4 sz, VarnodeData& res) const;
    int4 getSlot(const Address& addr, int4 skip) const;
    AddrSpace* getSpace(void) const {
        return spaceid;
    } ///< Get the address space containing \b this entry
    uintb getBase(void) const {
        return addressbase;
    } ///< Get the starting offset of \b this entry
    Address getAddrBySlot(int4& slot, int4 sz, int4 typeAlign, bool justifyRight, const AddrSpaceManager* m) const;
    Address getAddrBySlot(int4& slot, int4 sz, int4 typeAlign, const AddrSpaceManager* m) const;
    void decode(Decoder& decoder, bool normalstack, bool grouped, list<ParamEntry>& curList);
    bool isParamCheckHigh(void) const {
        return ((flags & extracheck_high) != 0);
    } ///< Return \b true if there is a high overlap
    bool isParamCheckLow(void) const {
        return ((flags & extracheck_low) != 0);
    } ///< Return \b true if there is a low overlap
    static void orderWithinGroup(const ParamEntry& entry1,
                                 const ParamEntry& entry2); ///< Enforce ParamEntry group ordering rules
};

/// \brief Class for storing ParamEntry objects in an interval range (rangemap)
class ParamEntryRange {
    uintb first;       ///< Starting offset of the ParamEntry's range
    uintb last;        ///< Ending offset of the ParamEntry's range
    int4 position;     ///< Position of the ParamEntry within the entire prototype list
    ParamEntry* entry; ///< Pointer to the actual ParamEntry

    /// \brief Helper class for initializing ParamEntryRange in a range map
    class InitData {
        friend class ParamEntryRange;
        int4 position;     ///< Position (within the full list) being assigned to the ParamEntryRange
        ParamEntry* entry; ///< Underlying ParamEntry being assigned to the ParamEntryRange
    public:
        InitData(int4 pos, ParamEntry* e) {
            position = pos;
            entry = e;
        } ///< Constructor
    };

    /// \brief Helper class for subsorting on position
    class SubsortPosition {
        int4 position; ///< The position value
    public:
        SubsortPosition(void) {} ///< Constructor for use with rangemap
        SubsortPosition(int4 pos) {
            position = pos;
        } ///< Construct given position
        SubsortPosition(bool val) {
            position = val ? 1000000 : 0;
        } ///< Constructor minimal/maximal subsort
        bool operator<(const SubsortPosition& op2) {
            return position < op2.position;
        } ///< Compare operation
    };

public:
    typedef uintb linetype;              ///< The linear element for a rangemap
    typedef SubsortPosition subsorttype; ///< The sub-sort object for a rangemap
    typedef InitData inittype;           ///< Initialization data for a ScopeMapper

    ParamEntryRange(const inittype& data, uintb f, uintb l) {
        first = f;
        last = l;
        position = data.position;
        entry = data.entry;
    } ///< Initialize the range
    uintb getFirst(void) const {
        return first;
    } ///< Get the first address in the range
    uintb getLast(void) const {
        return last;
    } ///< Get the last address in the range
    subsorttype getSubsort(void) const {
        return SubsortPosition(position);
    } ///< Get the sub-subsort object
    ParamEntry* getParamEntry(void) const {
        return entry;
    } ///< Get pointer to actual ParamEntry
};
typedef rangemap<ParamEntryRange> ParamEntryResolver; ///< A map from offset to ParamEntry

/// \brief A register or memory register that may be used to pass a parameter or return value
///
/// The parameter recovery utilities (see ParamActive) use this to denote a putative
/// parameter passing storage location. It is made up of the address and size of the memory range,
/// a set of properties about the use of the range (as a parameter) in context, and a link to
/// the matching part of the PrototypeModel.
///
/// Data-flow for the putative parameter is held directly by a Varnode.  To quickly map to the
/// Varnode (which may or may not exist at points during the ParamTrial lifetime), the concept
/// of \b slot is used.  ParamTrials are assigned a \e slot, starting at 1.  For sub-function parameters,
/// this represents the actual input index of the Varnode in the corresponding CALL or CALLIND op.
/// For parameters, this gives the position within the list of possible input Varnodes in address order.
/// The \e slot ordering varies over the course of analysis and is unlikely to match
/// the final parameter ordering.  The ParamTrial comparator sorts the trials in final parameter ordering.
class ParamTrial {
public:
    enum {
        checked = 1,                ///< Trial has been checked
        used = 2,                   ///< Trial is definitely used  (final verdict)
        defnouse = 4,               ///< Trial is definitely not used
        active = 8,                 ///< Trial looks active (hint that it is used)
        unref = 0x10,               ///< There is no direct reference to this parameter trial
        killedbycall = 0x20,        ///< Data in this location is unlikely to flow thru a func and still be a param
        rem_formed = 0x40,          ///< The trial is built out of a remainder operation
        indcreate_formed = 0x80,    ///< The trial is built out of an indirect creation
        condexe_effect = 0x100,     ///< This trial may be affected by conditional execution
        ancestor_realistic = 0x200, ///< Trial has a realistic ancestor
        ancestor_solid = 0x400      ///< Solid movement into the Varnode
    };

private:
    uint4 flags;             ///< Boolean properties of the trial
    Address addr;            ///< Starting address of the memory range
    int4 size;               ///< Number of bytes in the memory range
    int4 slot;               ///< Slot assigned to this trial
    const ParamEntry* entry; ///< PrototypeModel entry matching this trial
    int4 offset;             ///< "justified" offset into entry
    int4 fixedPosition;      ///< argument position if a fixed arg of a varargs function, else -1
public:
    /// \brief Construct from components
    ParamTrial(const Address& ad, int4 sz, int4 sl) {
        addr = ad;
        size = sz;
        slot = sl;
        flags = 0;
        entry = (ParamEntry*)0;
        offset = -1;
        fixedPosition = -1;
    }
    const Address& getAddress(void) const {
        return addr;
    } ///< Get the starting address of \b this trial
    int4 getSize(void) const {
        return size;
    } ///< Get the number of bytes in \b this trial
    int4 getSlot(void) const {
        return slot;
    } ///< Get the \e slot associated with \b this trial
    void setSlot(int4 val) {
        slot = val;
    } ///< Set the \e slot associated with \b this trial
    const ParamEntry* getEntry(void) const {
        return entry;
    } ///< Get the model entry associated with \b this trial
    int4 getOffset(void) const {
        return offset;
    } ///< Get the offset associated with \b this trial
    void setEntry(const ParamEntry* ent, int4 off) {
        entry = ent;
        offset = off;
    } ///< Set the model entry for this trial
    void markUsed(void) {
        flags |= used;
    } ///< Mark the trial as a formal parameter
    void markActive(void) {
        flags |= (active | checked);
    } ///< Mark that trial is actively used (in data-flow)
    void markInactive(void) {
        flags &= ~((uint4)active);
        flags |= checked;
    } ///< Mark that trial is not actively used
    void markNoUse(void) {
        flags &= ~((uint4)(active | used));
        flags |= (checked | defnouse);
    } ///< Mark trial as definitely \e not a parameter
    void markUnref(void) {
        flags |= (unref | checked);
        slot = -1;
    } ///< Mark that \b this trial has no Varnode representative
    void markKilledByCall(void) {
        flags |= killedbycall;
    } ///< Mark that \b this storage is \e killed-by-call
    bool isChecked(void) const {
        return ((flags & checked) != 0);
    } ///< Has \b this trial been checked
    bool isActive(void) const {
        return ((flags & active) != 0);
    } ///< Is \b this trial actively used in data-flow
    bool isDefinitelyNotUsed(void) const {
        return ((flags & defnouse) != 0);
    } ///< Is \b this trial as definitely not a parameter
    bool isUsed(void) const {
        return ((flags & used) != 0);
    } ///< Is \b this trial as a formal parameter
    bool isUnref(void) const {
        return ((flags & unref) != 0);
    } ///< Does \b this trial not have a Varnode representative
    bool isKilledByCall(void) const {
        return ((flags & killedbycall) != 0);
    } ///< Is \b this storage \e killed-by-call
    void setRemFormed(void) {
        flags |= rem_formed;
    } ///< Mark that \b this is formed by a INT_REM operation
    bool isRemFormed(void) const {
        return ((flags & rem_formed) != 0);
    } ///< Is \b this formed by a INT_REM operation
    void setIndCreateFormed(void) {
        flags |= indcreate_formed;
    } ///< Mark \b this trial as formed by \e indirect \e creation
    bool isIndCreateFormed(void) const {
        return ((flags & indcreate_formed) != 0);
    } ///< Is \b this trial formed by \e indirect \e creation
    void setCondExeEffect(void) {
        flags |= condexe_effect;
    } ///< Mark \b this trial as possibly affected by conditional execution
    bool hasCondExeEffect(void) const {
        return ((flags & condexe_effect) != 0);
    } ///< Is \b this trial possibly affected by conditional execution
    void setAncestorRealistic(void) {
        flags |= ancestor_realistic;
    } ///< Mark \b this as having a realistic ancestor
    bool hasAncestorRealistic(void) const {
        return ((flags & ancestor_realistic) != 0);
    } ///< Does \b this have a realistic ancestor
    void setAncestorSolid(void) {
        flags |= ancestor_solid;
    } ///< Mark \b this as showing solid movement into Varnode
    bool hasAncestorSolid(void) const {
        return ((flags & ancestor_solid) != 0);
    } ///< Does \b this show solid movement into Varnode
    int4 slotGroup(void) const {
        return entry->getSlot(addr, size - 1);
    } ///< Get position of \b this within its parameter \e group
    void setAddress(const Address& ad, int4 sz) {
        addr = ad;
        size = sz;
    } ///< Reset the memory range of \b this trial
    ParamTrial splitHi(int4 sz) const;                      ///< Create a trial representing the first part of \b this
    ParamTrial splitLo(int4 sz) const;                      ///< Create a trial representing the last part of \b this
    bool testShrink(const Address& newaddr, int4 sz) const; ///< Test if \b this trial can be made smaller
    bool operator<(const ParamTrial& b) const;              ///< Sort trials in formal parameter order
    void setFixedPosition(int4 pos) {
        fixedPosition = pos;
    } ///< Set fixed position
    static bool fixedPositionCompare(const ParamTrial& a,
                                     const ParamTrial& b); ///< Sort by fixed position; stable for fixedPosition = -1
};

/// \brief Container class for ParamTrial objects
///
/// The parameter analysis algorithms use this class to maintain the collection
/// of parameter trials being actively considered for a given function. It holds the
/// ParamTrial objects and other information about the current state of analysis.
///
/// Trials are maintained in two stages, \e before parameter decisions have been made and \e after.
/// Before, trials are in input index order relative to the CALL or CALLIND op for a sub-function, or
/// they are in address order for input Varnodes to the active function.
/// After, the trials are put into formal parameter order, as dictated by the PrototypeModel.
class ParamActive {
    vector<ParamTrial> trial; ///< The list of parameter trials
    int4 slotbase;            ///< Slot where next parameter will go
    int4 stackplaceholder;    ///< Which call input slot holds the stack placeholder
    int4 numpasses;           ///< Number of attempts at evaluating parameters
    int4 maxpass;             ///< Number of passes before we assume we have seen all params
    bool isfullychecked;      ///< True if all trials are fully examined (and no new trials are expected)
    bool needsfinalcheck;     ///< Should a final pass be made on trials (to take into account control-flow changes)
    bool recoversubcall;      ///< True if \b this is being used to recover prototypes of a sub-function call
    bool joinReverse;         ///< True if varnodes should be joined in reverse order
public:
    ParamActive(bool recoversub);                     ///< Construct an empty container
    void clear(void);                                 ///< Reset to an empty container
    void registerTrial(const Address& addr, int4 sz); ///< Add a new trial to the container
    int4 getNumTrials(void) const {
        return trial.size();
    } ///< Get the number of trials in \b this container
    ParamTrial& getTrial(int4 i) {
        return trial[i];
    } ///< Get the i-th trial
    const ParamTrial& getTrialForInputVarnode(int4 slot) const; ///< Get trial corresponding to the given input Varnode
    int4 whichTrial(const Address& addr, int4 sz) const; ///< Get the trial overlapping with the given memory range
    bool needsFinalCheck(void) const {
        return needsfinalcheck;
    } ///< Is a final check required
    void markNeedsFinalCheck(void) {
        needsfinalcheck = true;
    } ///< Mark that a final check is required
    bool isJoinReverse(void) const {
        return joinReverse;
    } ///< Do Varnodes need to be joined in reverse order
    void setJoinReverse(void) {
        joinReverse = true;
    } ///< Mark that varnodes need to be joined in reverse order
    bool isRecoverSubcall(void) const {
        return recoversubcall;
    } ///< Are these trials for a call to a sub-function
    bool isFullyChecked(void) const {
        return isfullychecked;
    } ///< Are all trials checked with no new trials expected
    void markFullyChecked(void) {
        isfullychecked = true;
    } ///< Mark that all trials are checked
    void setPlaceholderSlot(void) {
        stackplaceholder = slotbase;
        slotbase += 1;
    } ///< Establish a stack placedholder slot
    void freePlaceholderSlot(void); ///< Free the stack placeholder slot
    int4 getNumPasses(void) const {
        return numpasses;
    } ///< How many trial analysis passes were performed
    int4 getMaxPass(void) const {
        return maxpass;
    } ///< What is the maximum number of passes
    void setMaxPass(int4 val) {
        maxpass = val;
    } ///< Set the maximum number of passes
    void finishPass(void) {
        numpasses += 1;
    } ///< Mark that an analysis pass has completed
    void sortTrials(void) {
        sort(trial.begin(), trial.end());
    } ///< Sort the trials in formal parameter order
    void sortFixedPosition(void) {
        sort(trial.begin(), trial.end(), ParamTrial::fixedPositionCompare);
    } ///< sort the trials by fixed position then <
    void deleteUnusedTrials(void);                           ///< Remove trials that were found not to be parameters
    void splitTrial(int4 i, int4 sz);                        ///< Split the given trial in two
    void joinTrial(int4 slot, const Address& addr, int4 sz); ///< Join adjacent parameter trials
    int4 getNumUsed(void) const;                             ///< Get number of trials marked as formal parameters

    /// \brief Test if the given trial can be shrunk to the given range
    ///
    /// \param i is the index of the given trial
    /// \param addr is the new address
    /// \param sz is the new size
    /// \return true if the trial can be shrunk to the new range
    bool testShrink(int4 i, const Address& addr, int4 sz) const {
        return trial[i].testShrink(addr, sz);
    }

    /// \brief Shrink the given trial to a new given range
    ///
    /// \param i is the index of the given trial
    /// \param addr is the new range's starting address
    /// \param sz is the new range's size in bytes
    void shrink(int4 i, const Address& addr, int4 sz) {
        trial[i].setAddress(addr, sz);
    }
};

/// \brief A special space for encoding FuncCallSpecs
///
/// It is efficient and convenient to store the main subfunction
/// object (FuncCallSpecs) in the pcode operation which is actually making the
/// call. This address space allows a FuncCallSpecs to be encoded
/// as an address which replaces the formally encoded address of
/// the function being called, when manipulating the operation
/// internally.  The space stored in the encoded address is
/// this special \b fspec space, and the offset is the actual
/// value of the pointer
class FspecSpace : public AddrSpace {
public:
    FspecSpace(AddrSpaceManager* m, const Translate* t, int4 ind); ///< Constructor
    virtual void encodeAttributes(Encoder& encoder, uintb offset) const;
    virtual void encodeAttributes(Encoder& encoder, uintb offset, int4 size) const;
    virtual void printRaw(ostream& s, uintb offset) const;
    virtual void decode(Decoder& decoder);
    static const string NAME; ///< Reserved name for the fspec space
};

/// \brief Basic elements of a parameter: address, data-type, properties
struct ParameterPieces {
    enum {
        isthis = 1,          ///< Parameter is "this" pointer
        hiddenretparm = 2,   ///< Parameter is hidden pointer to return value, mirrors Varnode::hiddenretparm
        indirectstorage = 4, ///< Parameter is indirect pointer to true parameter, mirrors Varnode::indirectstorage
        namelock = 8,        ///< Parameter's name is locked, mirrors Varnode::namelock
        typelock = 16,       ///< Parameter's data-type is locked, mirrors Varnode::typelock
        sizelock = 32        ///< Size of the parameter is locked (but not the data-type)
    };
    Address addr;                         ///< Storage address of the parameter
    Datatype* type;                       ///< The datatype of the parameter
    uint4 flags;                          ///< additional attributes of the parameter
    void swapMarkup(ParameterPieces& op); ///< Swap data-type markup between \b this and another parameter
    void assignAddressFromPieces(vector<VarnodeData>& pieces, bool mostToLeast, Architecture* glb);
};

/// \brief Raw components of a function prototype (obtained from parsing source code)
struct PrototypePieces {
    ProtoModel* model;         ///< (Optional) model on which prototype is based
    string name;               ///< Identifier (function name) associated with prototype
    Datatype* outtype;         ///< Return data-type
    vector<Datatype*> intypes; ///< Input data-types
    vector<string> innames;    ///< Identifiers for input types
    int4 firstVarArgSlot;      ///< First position of a variable argument, or -1 if not varargs
};

/// \brief Description of the indirect effect a sub-function has on a memory range
///
/// This object applies only to the specific memory range, which is seen from the
/// point of view of the calling function as a particular
/// sub-function gets called. The main enumeration below lists the possible effects.
class EffectRecord {
public:
    enum {
        unaffected = 1,     ///< The sub-function does not change the value at all
        killedbycall = 2,   ///< The memory is changed and is completely unrelated to its original value
        return_address = 3, ///< The memory is being used to store the return address
        unknown_effect = 4  ///< An unknown effect (indicates the absence of an EffectRecord)
    };

private:
    VarnodeData range; ///< The memory range affected
    uint4 type;        ///< The type of effect
public:
    EffectRecord(void) {} ///< Constructor for use with decode()
    EffectRecord(const EffectRecord& op2) {
        range = op2.range;
        type = op2.type;
    } ///< Copy constructor
    EffectRecord(const Address& addr, int4 size);   ///< Construct a memory range with an unknown effect
    EffectRecord(const ParamEntry& entry, uint4 t); ///< Construct an effect on a parameter storage location
    EffectRecord(const VarnodeData& addr, uint4 t); ///< Construct an effect on a memory range
    uint4 getType(void) const {
        return type;
    } ///< Get the type of effect
    Address getAddress(void) const {
        return Address(range.space, range.offset);
    } ///< Get the starting address of the affected range
    int4 getSize(void) const {
        return range.size;
    } ///< Get the size of the affected range
    bool operator==(const EffectRecord& op2) const; ///< Equality operator
    bool operator!=(const EffectRecord& op2) const; ///< Inequality operator
    void encode(Encoder& encoder) const;            ///< Encode the record to a stream
    void decode(uint4 grouptype, Decoder& decoder); ///< Decode the record from a stream
    static bool compareByAddress(const EffectRecord& op1, const EffectRecord& op2);
};

/// A group of ParamEntry objects that form a complete set for passing
/// parameters in one direction (either input or output). The main tasks this class must
/// perform are:
///   - possibleParam() Quick test if a Varnode could ever be a parameter with this prototype
///   - fillinMap()   Select trials completing prototype, given analysis info
///   - assignMap()   Derive slot->address map, given a list of types
///   - checkJoin()   Can two parameters be considered/converted into a single logical parameter
class ParamList {
public:
    enum {
        p_standard,     ///< Standard input parameter model
        p_standard_out, ///< Standard output (return value) model
        p_register,     ///< Unordered parameter passing locations model
        p_register_out, ///< Multiple possible return value locations model
        p_merged        ///< A merged model (multiple models merged together)
    };
    virtual ~ParamList(void) {}            ///< Destructor
    virtual uint4 getType(void) const = 0; ///< Get the type of parameter list

    /// \brief Given list of data-types, map the list positions to storage locations
    ///
    /// If we know the function prototype, recover how parameters are actually stored using the model.
    /// \param proto is the ordered list of data-types
    /// \param typefactory is the TypeFactory (for constructing pointers)
    /// \param res will contain the storage locations corresponding to the datatypes
    virtual void assignMap(const PrototypePieces& proto, TypeFactory& typefactory,
                           vector<ParameterPieces>& res) const = 0;

    /// \brief Given an unordered list of storage locations, calculate a function prototype
    ///
    /// A list of input (or output) trials is given, which may have holes, invalid inputs etc.  Decide
    /// on the formal ordered parameter list. Trials within the ParamActive are added, removed, or
    /// reordered as needed.
    /// \param active is the given list of trials
    virtual void fillinMap(ParamActive* active) const = 0;

    /// \brief Check if the given two storage locations can represent a single logical parameter
    ///
    /// Within the conventions of this model, do the two (hi/lo) locations represent
    /// consecutive parameter locations that can be replaced by a single logical parameter.
    /// \param hiaddr is the address of the most significant part of the value
    /// \param hisize is the size of the most significant part in bytes
    /// \param loaddr is the address of the least significant part of the value
    /// \param losize is the size of the least significant part in bytes
    /// \return \b true if the two pieces can be joined
    virtual bool checkJoin(const Address& hiaddr, int4 hisize, const Address& loaddr, int4 losize) const = 0;

    /// \brief Check if it makes sense to split a single storage location into two parameters
    ///
    /// A storage location and split point is provided, implying two new storage locations. Does
    /// \b this model allow these locations to be considered parameters.
    /// \param loc is the starting address of provided storage location
    /// \param size is the size of the location in bytes
    /// \param splitpoint is the number of bytes to consider in the first (in address order) piece
    /// \return \b true if the storage location can be split
    virtual bool checkSplit(const Address& loc, int4 size, int4 splitpoint) const = 0;

    /// \brief Characterize whether the given range overlaps parameter storage
    ///
    /// Does the range naturally fit inside a potential parameter entry from this list or does
    /// it contain a parameter entry. Return one of four enumerations indicating this characterization:
    ///   - no_containment - there is no containment between the range and any parameter in this list
    ///   - contains_unjustified - at least one parameter contains the range
    ///   - contains_justified - at least one parameter contains this range as its least significant bytes
    ///   - contained_by - no parameter contains this range, but the range contains at least one parameter
    /// \param loc is the starting address of the given range
    /// \param size is the number of bytes in the given range
    /// \return the characterization code
    virtual int4 characterizeAsParam(const Address& loc, int4 size) const = 0;

    /// \brief Does the given storage location make sense as a parameter
    ///
    /// Within \b this model, decide if the storage location can be considered a parameter.
    /// \param loc is the starting address of the storage location
    /// \param size is the number of bytes in the storage location
    /// \return \b true if the location can be a parameter
    virtual bool possibleParam(const Address& loc, int4 size) const = 0;

    /// \brief Pass-back the slot and slot size for the given storage location as a parameter
    ///
    /// This checks if the given storage location acts as a parameter in \b this model and
    /// passes back the number of slots that it occupies.
    /// \param loc is the starting address of the storage location
    /// \param size is the number of bytes in the storage location
    /// \param slot if the \e slot number to pass back
    /// \param slotsize is the number of consumed slots to pass back
    /// \return \b true if the location can be a parameter
    virtual bool possibleParamWithSlot(const Address& loc, int4 size, int4& slot, int4& slotsize) const = 0;

    /// \brief Pass-back the biggest parameter contained within the given range
    ///
    /// \param loc is the starting address of the given range
    /// \param size is the number of bytes in the range
    /// \param res will hold the parameter storage description being passed back
    /// \return \b true if there is at least one parameter contained in the range
    virtual bool getBiggestContainedParam(const Address& loc, int4 size, VarnodeData& res) const = 0;

    /// \brief Check if the given storage location looks like an \e unjustified parameter
    ///
    /// The storage for a value may be contained in a normal parameter location but be
    /// unjustified within that container, i.e. the least significant bytes are not being used.
    /// If this is the case, pass back the full parameter location and return \b true.
    /// \param loc is the starting address of the given storage
    /// \param size is the number of bytes in the given storage
    /// \param res is the full parameter storage to pass back
    /// \return \b true if the given storage is unjustified within its parameter container
    virtual bool unjustifiedContainer(const Address& loc, int4 size, VarnodeData& res) const = 0;

    /// \brief Get the type of extension and containing parameter for the given storage
    ///
    /// If the given storage is properly contained within a normal parameter and the model
    /// typically extends a small value into the full container, pass back the full container
    /// and the type of extension.
    /// \param addr is the starting address of the given storage
    /// \param size is the number of bytes in the given storage
    /// \param res is the parameter storage to pass back
    /// \return the extension operator (INT_ZEXT INT_SEXT) or INT_COPY if there is no extension.
    /// INT_PIECE indicates the extension is determined by the specific prototype.
    virtual OpCode assumedExtension(const Address& addr, int4 size, VarnodeData& res) const = 0;

    /// \brief Get the address space associated with any stack based parameters in \b this list.
    ///
    /// \return the stack address space, if \b this models parameters passed on the stack, NULL otherwise
    virtual AddrSpace* getSpacebase(void) const = 0;

    /// \brief Return \b true if \b this pointer occurs before an indirect return pointer
    ///
    /// The \e automatic parameters: \b this parameter and the \e hidden return value pointer both
    /// tend to be allocated from the initial general purpose registers reserved for parameter passing.
    /// This method returns \b true if the \b this parameter is allocated first.
    /// \return \b false if the \e hidden return value pointer is allocated first
    virtual bool isThisBeforeRetPointer(void) const = 0;

    /// \brief For a given address space, collect all the parameter locations within that space
    ///
    /// Pass back the memory ranges for any parameter that is stored in the given address space.
    /// \param spc is the given address space
    /// \param res will hold the set of matching memory ranges
    virtual void getRangeList(AddrSpace* spc, RangeList& res) const = 0;

    /// \brief Return the maximum heritage delay across all possible parameters
    ///
    /// Depending on the address space, data-flow for a parameter may not be available until
    /// extra transform passes have completed. This method returns the number of passes
    /// that must occur before we can guarantee that all parameters have data-flow info.
    /// \return the maximum number of passes across all parameters in \b this model
    virtual int4 getMaxDelay(void) const = 0;

    /// \brief Return \b true if ParamEntry locations should automatically be considered killed by call
    ///
    /// \return \b true if automatically assume \e killedbycall
    virtual bool isAutoKilledByCall(void) const = 0;

    /// \brief Restore the model from an \<input> or \<output> element in the stream
    ///
    /// \param decoder is the stream decoder
    /// \param effectlist is a container collecting EffectRecords across all parameters
    /// \param normalstack is \b true if parameters are pushed on the stack in the normal order
    virtual void decode(Decoder& decoder, vector<EffectRecord>& effectlist, bool normalstack) = 0;

    virtual ParamList* clone(void) const = 0; ///< Clone this parameter list model
};

/// \brief A standard model for parameters as an ordered list of storage resources
///
/// This is a configurable model for passing (input) parameters as a list to a function.
/// The model allows 1 or more resource lists based on data-type, either TYPE_UNKNOWN for
/// general purpose or TYPE_FLOAT for floating-point registers. Within a resource list,
/// any number of parameters can be used but they must come starting at the beginning of
/// the list with no \e holes (skipped resources). A resource list can include (at the end)
/// \e stack parameters that are allocated based on an alignment.  Optionally, the model supports
/// converting data-types larger than a specified size to pointers within the parameter list.
class ParamListStandard : public ParamList {
protected:
    int4 numgroup;              ///< Number of \e groups in this parameter convention
    int4 maxdelay;              ///< Maximum heritage delay across all parameters
    bool thisbeforeret;         ///< Does a \b this parameter come before a hidden return parameter
    bool autoKilledByCall;      ///< Are storage locations in \b this list automatically \e killed \e by \e call
    vector<int4> resourceStart; ///< The starting group for each resource section
    list<ParamEntry> entry;     ///< The ordered list of parameter entries
    vector<ParamEntryResolver*> resolverMap; ///< Map from space id to resolver
    list<ModelRule> modelRules;              ///< Rules to apply when assigning addresses
    AddrSpace* spacebase;                    ///< Address space containing relative offset parameters
    const AddrSpaceManager* glb;             ///< Owning manager
    const ParamEntry* findEntry(const Address& loc, int4 size,
                                bool just) const; ///< Given storage location find matching ParamEntry
    const ParamEntry* selectUnreferenceEntry(int4 grp,
                                             type_class prefType) const; ///< Select entry to fill an unreferenced param
    void buildTrialMap(ParamActive* active) const; ///< Build map from parameter trials to model ParamEntrys
    void separateSections(ParamActive* active, vector<int4>& trialStart) const;
    static void markGroupNoUse(ParamActive* active, int4 activeTrial, int4 trialStart);
    static void markBestInactive(ParamActive* active, int4 group, int4 groupStart, type_class prefType);
    static void forceExclusionGroup(ParamActive* active);
    static void forceNoUse(ParamActive* active, int4 start, int4 stop);
    static void forceInactiveChain(ParamActive* active, int4 maxchain, int4 start, int4 stop, int4 groupstart);
    void calcDelay(void); ///< Calculate the maximum heritage delay for any potential parameter in this list
    void addResolverRange(AddrSpace* spc, uintb first, uintb last, ParamEntry* paramEntry, int4 position);
    void populateResolver(void); ///< Build the ParamEntry resolver maps
    void parsePentry(Decoder& decoder, vector<EffectRecord>& effectlist, int4 groupid, bool normalstack,
                     bool splitFloat, bool grouped);
    void parseGroup(Decoder& decoder, vector<EffectRecord>& effectlist, int4 groupid, bool normalstack,
                    bool splitFloat);

public:
    ParamListStandard(void) {}                       ///< Construct for use with decode()
    ParamListStandard(const ParamListStandard& op2); ///< Copy constructor
    virtual ~ParamListStandard(void);
    const list<ParamEntry>& getEntry(void) const {
        return entry;
    } ///< Get the list of parameter entries
    const AddrSpaceManager* getManager(void) const {
        return glb;
    } ///< Get the owner
    bool isBigEndian(void) const {
        return entry.front().getSpace()->isBigEndian();
    } ///< Return \b true if resources are big endian
    void extractTiles(vector<const ParamEntry*>& tiles,
                      type_class type) const;    ///< Get registers of given storage class
    const ParamEntry* getStackEntry(void) const; ///< Get the stack entry
    uint4 assignAddressFallback(type_class resource, Datatype* tp, bool matchExact, vector<int4>& status,
                                ParameterPieces& param) const;
    uint4 assignAddress(Datatype* dt, const PrototypePieces& proto, int4 pos, TypeFactory& tlst, vector<int4>& status,
                        ParameterPieces& res) const;
    virtual uint4 getType(void) const {
        return p_standard;
    }
    virtual void assignMap(const PrototypePieces& proto, TypeFactory& typefactory, vector<ParameterPieces>& res) const;
    virtual void fillinMap(ParamActive* active) const;
    virtual bool checkJoin(const Address& hiaddr, int4 hisize, const Address& loaddr, int4 losize) const;
    virtual bool checkSplit(const Address& loc, int4 size, int4 splitpoint) const;
    virtual int4 characterizeAsParam(const Address& loc, int4 size) const;
    virtual bool possibleParam(const Address& loc, int4 size) const;
    virtual bool possibleParamWithSlot(const Address& loc, int4 size, int4& slot, int4& slotsize) const;
    virtual bool getBiggestContainedParam(const Address& loc, int4 size, VarnodeData& res) const;
    virtual bool unjustifiedContainer(const Address& loc, int4 size, VarnodeData& res) const;
    virtual OpCode assumedExtension(const Address& addr, int4 size, VarnodeData& res) const;
    virtual AddrSpace* getSpacebase(void) const {
        return spacebase;
    }
    virtual bool isThisBeforeRetPointer(void) const {
        return thisbeforeret;
    }
    virtual void getRangeList(AddrSpace* spc, RangeList& res) const;
    virtual int4 getMaxDelay(void) const {
        return maxdelay;
    }
    virtual bool isAutoKilledByCall(void) const {
        return autoKilledByCall;
    }
    virtual void decode(Decoder& decoder, vector<EffectRecord>& effectlist, bool normalstack);
    virtual ParamList* clone(void) const;
};

/// \brief A standard model for returning output parameters from a function
///
/// This has a more involved assignment strategy than its parent class.
/// Entries in the resource list are treated as a \e group, meaning that only one can
/// fit the desired storage size and type attributes of the return value. If no entry
/// fits, the return value is converted to a pointer data-type, storage allocation is
/// attempted again, and the return value is marked as a \e hidden return parameter
/// to inform the input model.
class ParamListStandardOut : public ParamListStandard {
    bool useFillinFallback; ///< If \b true, use fillinMapFallback
    void initialize(void);  ///< Cache ModelRule information
public:
    ParamListStandardOut(void) : ParamListStandard() {} ///< Constructor for use with decode()
    ParamListStandardOut(const ParamListStandardOut& op2) : ParamListStandard(op2) {
        useFillinFallback = op2.useFillinFallback;
    } ///< Copy constructor
    void fillinMapFallback(ParamActive* active, bool firstOnly) const;
    virtual uint4 getType(void) const {
        return p_standard_out;
    }
    virtual void assignMap(const PrototypePieces& proto, TypeFactory& typefactory, vector<ParameterPieces>& res) const;
    virtual void fillinMap(ParamActive* active) const;
    virtual bool possibleParam(const Address& loc, int4 size) const;
    virtual void decode(Decoder& decoder, vector<EffectRecord>& effectlist, bool normalstack);
    virtual ParamList* clone(void) const;
};

/// \brief A model for passing back return values from a function
///
/// This is a resource list of potential storage locations for a return value,
/// at most 1 of which will be chosen for a given function. This models a simple strategy
/// for selecting a storage location. When assigning based on data-type (assignMap), the first list
/// entry that fits is chosen.  When assigning from a set of actively used locations (fillinMap),
/// this class chooses the location that is the closest fitting match to an entry in the resource list.
class ParamListRegisterOut : public ParamListStandardOut {
public:
    ParamListRegisterOut(void) : ParamListStandardOut() {}                               ///< Constructor
    ParamListRegisterOut(const ParamListRegisterOut& op2) : ParamListStandardOut(op2) {} ///< Copy constructor
    virtual uint4 getType(void) const {
        return p_register_out;
    }
    virtual void assignMap(const PrototypePieces& proto, TypeFactory& typefactory, vector<ParameterPieces>& res) const;
    virtual ParamList* clone(void) const;
};

/// \brief An unstructured model for passing input parameters to a function.
///
/// This is the \b register model, meaning a collection of registers, any of which
/// can be used to pass a parameter.  This is nearly identical to ParamListStandard, but
/// rules banning \e holes are not enforced, any subset of the resource list can be used.
/// This makes sense for executables where parameters follow no conventions or only loose
/// conventions. The assignMap() method may make less sense in this scenario.
class ParamListRegister : public ParamListStandard {
public:
    ParamListRegister(void) : ParamListStandard() {}                            ///< Constructor for use with decode()
    ParamListRegister(const ParamListRegister& op2) : ParamListStandard(op2) {} ///< Copy constructor
    virtual uint4 getType(void) const {
        return p_register;
    }
    virtual void fillinMap(ParamActive* active) const;
    virtual ParamList* clone(void) const;
};

/// \brief A union of other input parameter passing models
///
/// This model is viewed as a union of a constituent set of resource lists.
/// This allows initial data-flow analysis to proceed when the exact model
/// isn't known.  The assignMap() and fillinMap() methods are disabled for
/// instances of this class. The controlling prototype model (ProtoModelMerged)
/// decides from among the constituent ParamList models before these routines
/// need to be invoked.
class ParamListMerged : public ParamListStandard {
public:
    ParamListMerged(void) : ParamListStandard() {}                          ///< Constructor for use with decode
    ParamListMerged(const ParamListMerged& op2) : ParamListStandard(op2) {} ///< Copy constructor
    void foldIn(const ParamListStandard& op2);                              ///< Add another model to the union
    void finalize(void) {
        populateResolver();
    } ///< Fold-ins are finished, finalize \b this
    virtual uint4 getType(void) const {
        return p_merged;
    }
    virtual void assignMap(const PrototypePieces& proto, TypeFactory& typefactory, vector<ParameterPieces>& res) const {
        throw LowlevelError("Cannot assign prototype before model has been resolved");
    }
    virtual void fillinMap(ParamActive* active) const {
        throw LowlevelError("Cannot determine prototype before model has been resolved");
    }
    virtual ParamList* clone(void) const;
};

/// \brief A \b prototype \b model: a model for passing parameters between functions
///
/// This encompasses both input parameters and return values. It attempts to
/// describe the ABI, Application Binary Interface, of the processor or compiler.
/// Any number of function prototypes (FuncProto) can be implemented under a
/// \b prototype \b model, which represents a static rule set the compiler uses
/// to decide:
///   - Storage locations for input parameters
///   - Storage locations for return values
///   - Expected side-effects of a function on other (non-parameter) registers and storage locations
///   - Behavior of the stack and the stack pointer across function calls
///
/// Major analysis concerns are:
///   - Recovering function prototypes from data-flow information: deriveInputMap() and deriveOutputMap()
///   - Calculating parameter storage locations given a function prototype: assignParameterStorage()
///   - Behavior of data-flow around call sites
///
/// A prototype model supports the concept of \b extrapop, which is defined as the change in
/// value of the stack pointer (or the number of bytes popped from the stack) across a call.
/// This value is calculated starting from the point of the p-code CALL or CALLIND op, when the
/// stack parameters have already been pushed by the calling function. So \e extrapop only reflects
/// changes made by the callee.
class ProtoModel {
    friend class ProtoModelMerged;
    Architecture* glb;                   ///< The Architecture owning this prototype model
    string name;                         ///< Name of the model
    int4 extrapop;                       ///< Extra bytes popped from stack
    ParamList* input;                    ///< Resource model for input parameters
    ParamList* output;                   ///< Resource model for output parameters
    const ProtoModel* compatModel;       ///< The model \b this is a copy of
    vector<EffectRecord> effectlist;     ///< List of side-effects
    vector<VarnodeData> likelytrash;     ///< Storage locations potentially carrying \e trash values
    vector<VarnodeData> internalstorage; ///< Registers that hold internal compiler constants
    int4 injectUponEntry;                ///< Id of injection to perform at beginning of function (-1 means not used)
    int4 injectUponReturn;        ///< Id of injection to perform after a call to this function (-1 means not used)
    RangeList localrange;         ///< Memory range(s) of space-based locals
    RangeList paramrange;         ///< Memory range(s) of space-based parameters
    bool stackgrowsnegative;      ///< True if stack parameters have (normal) low address to high address ordering
    bool hasThis;                 ///< True if this model has a \b this parameter (auto-parameter)
    bool isConstruct;             ///< True if this model is a constructor for a particular object
    bool isPrinted;               ///< True if this model should be printed as part of function declarations
    void defaultLocalRange(void); ///< Set the default stack range used for local variables
    void defaultParamRange(void); ///< Set the default stack range used for input parameters
    void buildParamList(const string& strategy); ///< Establish the main resource lists for input and output parameters.
public:
    enum {
        extrapop_unknown = 0x8000 ///< Reserved extrapop value meaning the function's \e extrapop is unknown
    };
    ProtoModel(Architecture* g);                         ///< Constructor for use with decode()
    ProtoModel(const string& nm, const ProtoModel& op2); ///< Copy constructor changing the name
    virtual ~ProtoModel(void);                           ///< Destructor
    const string& getName(void) const {
        return name;
    } ///< Get the name of the prototype model
    Architecture* getArch(void) const {
        return glb;
    } ///< Get the owning Architecture
    const ProtoModel* getAliasParent(void) const {
        return compatModel;
    } ///< Return \e model \b this is an alias of (or null)
    uint4 hasEffect(const Address& addr,
                    int4 size) const; ///< Determine side-effect of \b this on the given memory range
    int4 getExtraPop(void) const {
        return extrapop;
    } ///< Get the stack-pointer \e extrapop for \b this model
    void setExtraPop(int4 ep) {
        extrapop = ep;
    } ///< Set the stack-pointer \e extrapop
    int4 getInjectUponEntry(void) const {
        return injectUponEntry;
    } ///< Get the inject \e uponentry id
    int4 getInjectUponReturn(void) const {
        return injectUponReturn;
    } ///< Get the inject \e uponreturn id
    bool
    isCompatible(const ProtoModel* op2) const; ///< Return \b true if other given model can be substituted for \b this

    /// \brief Given a list of input \e trials, derive the most likely input prototype
    ///
    /// Trials are sorted and marked as \e used or not.
    /// \param active is the collection of Varnode input trials
    void deriveInputMap(ParamActive* active) const {
        input->fillinMap(active);
    }

    /// \brief Given a list of output \e trials, derive the most likely output prototype
    ///
    /// One trial (at most) is marked \e used and moved to the front of the list
    /// \param active is the collection of output trials
    void deriveOutputMap(ParamActive* active) const {
        output->fillinMap(active);
    }

    void assignParameterStorage(const PrototypePieces& proto, vector<ParameterPieces>& res, bool ignoreOutputError);

    /// \brief Check if the given two input storage locations can represent a single logical parameter
    ///
    /// Within the conventions of this model, do the two (hi/lo) locations represent
    /// consecutive input parameter locations that can be replaced by a single logical parameter.
    /// \param hiaddr is the address of the most significant part of the value
    /// \param hisize is the size of the most significant part in bytes
    /// \param loaddr is the address of the least significant part of the value
    /// \param losize is the size of the least significant part in bytes
    /// \return \b true if the two pieces can be joined
    bool checkInputJoin(const Address& hiaddr, int4 hisize, const Address& loaddr, int4 losize) const {
        return input->checkJoin(hiaddr, hisize, loaddr, losize);
    }

    /// \brief Check if the given two output storage locations can represent a single logical return value
    ///
    /// Within the conventions of this model, do the two (hi/lo) locations represent
    /// consecutive locations that can be replaced by a single logical return value.
    /// \param hiaddr is the address of the most significant part of the value
    /// \param hisize is the size of the most significant part in bytes
    /// \param loaddr is the address of the least significant part of the value
    /// \param losize is the size of the least significant part in bytes
    /// \return \b true if the two pieces can be joined
    bool checkOutputJoin(const Address& hiaddr, int4 hisize, const Address& loaddr, int4 losize) const {
        return output->checkJoin(hiaddr, hisize, loaddr, losize);
    }

    /// \brief Check if it makes sense to split a single storage location into two input parameters
    ///
    /// A storage location and split point is provided, implying two new storage locations. Does
    /// \b this model allow these locations to be considered separate parameters.
    /// \param loc is the starting address of provided storage location
    /// \param size is the size of the location in bytes
    /// \param splitpoint is the number of bytes to consider in the first (in address order) piece
    /// \return \b true if the storage location can be split
    bool checkInputSplit(const Address& loc, int4 size, int4 splitpoint) const {
        return input->checkSplit(loc, size, splitpoint);
    }

    const RangeList& getLocalRange(void) const {
        return localrange;
    } ///< Get the range of (possible) local stack variables
    const RangeList& getParamRange(void) const {
        return paramrange;
    } ///< Get the range of (possible) stack parameters
    vector<EffectRecord>::const_iterator effectBegin(void) const {
        return effectlist.begin();
    } ///< Get an iterator to the first EffectRecord
    vector<EffectRecord>::const_iterator effectEnd(void) const {
        return effectlist.end();
    } ///< Get an iterator to the last EffectRecord
    vector<VarnodeData>::const_iterator trashBegin(void) const {
        return likelytrash.begin();
    } ///< Get an iterator to the first \e likelytrash
    vector<VarnodeData>::const_iterator trashEnd(void) const {
        return likelytrash.end();
    } ///< Get an iterator to the last \e likelytrash
    vector<VarnodeData>::const_iterator internalBegin(void) const {
        return internalstorage.begin();
    } ///< Get an iterator to the first \e internalstorage
    vector<VarnodeData>::const_iterator internalEnd(void) const {
        return internalstorage.end();
    } ///< Get an iterator to the last \e internalstorage

    /// \brief Characterize whether the given range overlaps parameter storage
    ///
    /// Does the range naturally fit inside a potential parameter entry from this model or does
    /// it contain a parameter entry. Return one of four values indicating this characterization:
    ///   - no_containment - there is no containment between the range and any parameter in this list
    ///   - contains_unjustified - at least one parameter contains the range
    ///   - contains_justified - at least one parameter contains this range as its least significant bytes
    ///   - contained_by - no parameter contains this range, but the range contains at least one parameter
    /// \param loc is the starting address of the given range
    /// \param size is the number of bytes in the given range
    /// \return the characterization code
    int4 characterizeAsInputParam(const Address& loc, int4 size) const {
        return input->characterizeAsParam(loc, size);
    }

    /// \brief Characterize whether the given range overlaps output storage
    ///
    /// Does the range naturally fit inside a potential output entry from this model or does
    /// it contain an output entry. Return one of four values indicating this characterization:
    ///   - no_containment - there is no containment between the range and any parameter in this list
    ///   - contains_unjustified - at least one parameter contains the range
    ///   - contains_justified - at least one parameter contains this range as its least significant bytes
    ///   - contained_by - no parameter contains this range, but the range contains at least one parameter
    /// \param loc is the starting address of the given range
    /// \param size is the number of bytes in the given range
    /// \return the characterization code
    int4 characterizeAsOutput(const Address& loc, int4 size) const {
        return output->characterizeAsParam(loc, size);
    }

    /// \brief Does the given storage location make sense as an input parameter
    ///
    /// Within \b this model, decide if the storage location can be considered an input parameter.
    /// \param loc is the starting address of the storage location
    /// \param size is the number of bytes in the storage location
    /// \return \b true if the location can be a parameter
    bool possibleInputParam(const Address& loc, int4 size) const {
        return input->possibleParam(loc, size);
    }

    /// \brief Does the given storage location make sense as a return value
    ///
    /// Within \b this model, decide if the storage location can be considered an output parameter.
    /// \param loc is the starting address of the storage location
    /// \param size is the number of bytes in the storage location
    /// \return \b true if the location can be a parameter
    bool possibleOutputParam(const Address& loc, int4 size) const {
        return output->possibleParam(loc, size);
    }

    /// \brief Pass-back the slot and slot size for the given storage location as an input parameter
    ///
    /// This checks if the given storage location acts as an input parameter in \b this model and
    /// passes back the number of slots that it occupies.
    /// \param loc is the starting address of the storage location
    /// \param size is the number of bytes in the storage location
    /// \param slot if the \e slot number to pass back
    /// \param slotsize is the number of consumed slots to pass back
    /// \return \b true if the location can be a parameter
    bool possibleInputParamWithSlot(const Address& loc, int4 size, int4& slot, int4& slotsize) const {
        return input->possibleParamWithSlot(loc, size, slot, slotsize);
    }

    /// \brief Pass-back the slot and slot size for the given storage location as a return value
    ///
    /// This checks if the given storage location acts as an output parameter in \b this model and
    /// passes back the number of slots that it occupies.
    /// \param loc is the starting address of the storage location
    /// \param size is the number of bytes in the storage location
    /// \param slot if the \e slot number to pass back
    /// \param slotsize is the number of consumed slots to pass back
    /// \return \b true if the location can be a parameter
    bool possibleOutputParamWithSlot(const Address& loc, int4 size, int4& slot, int4& slotsize) const {
        return output->possibleParamWithSlot(loc, size, slot, slotsize);
    }

    /// \brief Check if the given storage location looks like an \e unjustified input parameter
    ///
    /// The storage for a value may be contained in a normal parameter location but be
    /// unjustified within that container, i.e. the least significant bytes are not being used.
    /// If this is the case, pass back the full parameter location and return \b true.
    /// \param loc is the starting address of the given storage
    /// \param size is the number of bytes in the given storage
    /// \param res is the full parameter storage to pass back
    /// \return \b true if the given storage is unjustified within its parameter container
    bool unjustifiedInputParam(const Address& loc, int4 size, VarnodeData& res) const {
        return input->unjustifiedContainer(loc, size, res);
    }

    /// \brief Get the type of extension and containing input parameter for the given storage
    ///
    /// If the given storage is properly contained within a normal parameter and the model
    /// typically extends a small value into the full container, pass back the full container
    /// and the type of extension.
    /// \param addr is the starting address of the given storage
    /// \param size is the number of bytes in the given storage
    /// \param res is the parameter storage to pass back
    /// \return the extension operator (INT_ZEXT INT_SEXT) or INT_COPY if there is no extension.
    /// INT_PIECE indicates the extension is determined by the specific prototype.
    OpCode assumedInputExtension(const Address& addr, int4 size, VarnodeData& res) const {
        return input->assumedExtension(addr, size, res);
    }

    /// \brief Get the type of extension and containing return value location for the given storage
    ///
    /// If the given storage is properly contained within a normal return value location and the model
    /// typically extends a small value into the full container, pass back the full container
    /// and the type of extension.
    /// \param addr is the starting address of the given storage
    /// \param size is the number of bytes in the given storage
    /// \param res is the parameter storage to pass back
    /// \return the extension operator (INT_ZEXT INT_SEXT) or INT_COPY if there is no extension.
    /// INT_PIECE indicates the extension is determined by the specific prototype.
    OpCode assumedOutputExtension(const Address& addr, int4 size, VarnodeData& res) const {
        return output->assumedExtension(addr, size, res);
    }

    /// \brief Pass-back the biggest input parameter contained within the given range
    ///
    /// \param loc is the starting address of the given range
    /// \param size is the number of bytes in the range
    /// \param res will hold the parameter storage description being passed back
    /// \return \b true if there is at least one parameter contained in the range
    bool getBiggestContainedInputParam(const Address& loc, int4 size, VarnodeData& res) const {
        return input->getBiggestContainedParam(loc, size, res);
    }

    /// \brief Pass-back the biggest possible output parameter contained within the given range
    ///
    /// \param loc is the starting address of the given range
    /// \param size is the number of bytes in the range
    /// \param res will hold the storage description being passed back
    /// \return \b true if there is at least one possible output parameter contained in the range
    bool getBiggestContainedOutput(const Address& loc, int4 size, VarnodeData& res) const {
        return output->getBiggestContainedParam(loc, size, res);
    }

    AddrSpace* getSpacebase(void) const {
        return input->getSpacebase();
    } ///< Get the stack space associated with \b this model
    bool isStackGrowsNegative(void) const {
        return stackgrowsnegative;
    } ///< Return \b true if the stack \e grows toward smaller addresses
    bool hasThisPointer(void) const {
        return hasThis;
    } ///< Is \b this a model for (non-static) class methods
    bool isConstructor(void) const {
        return isConstruct;
    } ///< Is \b this model for class constructors
    bool printInDecl(void) const {
        return isPrinted;
    } ///< Return \b true if name should be printed in function declarations
    void setPrintInDecl(bool val) {
        isPrinted = val;
    } ///< Set whether \b this name should be printed in function declarations

    /// \brief Return the maximum heritage delay across all possible input parameters
    ///
    /// Depending on the address space, data-flow for a parameter may not be available until
    /// extra transform passes have completed. This method returns the number of passes
    /// that must occur before we can guarantee that all parameters have data-flow info.
    /// \return the maximum number of passes across all input parameters in \b this model
    int4 getMaxInputDelay(void) const {
        return input->getMaxDelay();
    }

    /// \brief Return the maximum heritage delay across all possible return values
    ///
    /// Depending on the address space, data-flow for a parameter may not be available until
    /// extra transform passes have completed. This method returns the number of passes
    /// that must occur before we can guarantee that any return value has data-flow info.
    /// \return the maximum number of passes across all output parameters in \b this model
    int4 getMaxOutputDelay(void) const {
        return output->getMaxDelay();
    }

    /// \brief Does \b this model automatically consider potential output locations as killed by call
    ///
    /// \return \b true if output locations should be considered killed by call
    bool isAutoKilledByCall(void) const {
        return output->isAutoKilledByCall();
    }

    /// \brief Is \b this a merged prototype model
    ///
    /// \return \b true if \b this is a merged form of multiple independent prototype models
    virtual bool isMerged(void) const {
        return false;
    }

    /// \brief If \b this an unrecognized prototype model
    ///
    /// \return \b true if \b this is a placeholder for an unrecognized prototype model name
    virtual bool isUnknown(void) const {
        return false;
    }
    virtual void decode(Decoder& decoder); ///< Restore \b this model from a stream
    static uint4 lookupEffect(const vector<EffectRecord>& efflist, const Address& addr, int4 size);
    static int4 lookupRecord(const vector<EffectRecord>& efflist, int4 listSize, const Address& addr, int4 size);
};

/// \brief An unrecognized prototype model
///
/// This kind of model is created for function prototypes that specify a model name for which
/// there is no matching object.  A model is created for the name by cloning behavior from a
/// placeholder model, usually the \e default model.  This object mostly behaves like its placeholder
/// model but can identify itself as an \e unknown model and adopts the unrecognized model name.
class UnknownProtoModel : public ProtoModel {
    ProtoModel* placeholderModel; ///< The model whose behavior \b this adopts as a behavior placeholder
public:
    UnknownProtoModel(const string& nm, ProtoModel* placeHold) : ProtoModel(nm, *placeHold) {
        placeholderModel = placeHold;
    } ///< Constructor
    ProtoModel* getPlaceholderModel(void) const {
        return placeholderModel;
    } ///< Retrieve the placeholder model
    virtual bool isUnknown(void) const {
        return true;
    }
};

/// \brief Class for calculating "goodness of fit" of parameter trials against a prototype model
///
/// The class is instantiated with a prototype model (ProtoModel). A set of Varnode parameter trials
/// are registered by calling addParameter() for each trial.  Then calling doScore() computes a score
/// that evaluates how well the set of registered trials fit the prototype model.  A lower score
/// indicates a better fit.
class ScoreProtoModel {
    /// \brief A record mapping trials to parameter entries in the prototype model
    class PEntry {
    public:
        int4 origIndex; ///< Original index of trial
        int4 slot;      ///< Matching slot within the resource list
        int4 size;      ///< Number of slots occupied
        /// \brief Compare PEntry objects by slot
        ///
        /// \param op2 is the PEntry to compare \b this to
        /// \return \b true if \b this should be ordered before the other PEntry
        bool operator<(const PEntry& op2) const {
            return (slot < op2.slot);
        }
    };
    bool isinputscore;       ///< True if scoring against input parameters, \b false for outputs
    vector<PEntry> entry;    ///< Map of parameter entries corresponding to trials
    const ProtoModel* model; ///< Prototype model to score against
    int4 finalscore;         ///< The final fitness score
    int4 mismatch;           ///< Number of trials that don't fit the prototype model at all
public:
    ScoreProtoModel(bool isinput, const ProtoModel* mod, int4 numparam); ///< Constructor
    void addParameter(const Address& addr, int4 sz);                     ///< Register a trial to be scored
    void doScore(void);                                                  ///< Compute the fitness score
    int4 getScore(void) const {
        return finalscore;
    } ///< Get the fitness score
    int4 getNumMismatch(void) const {
        return mismatch;
    } ///< Get the number of mismatched trials
};

/// \brief A prototype model made by merging together other models
///
/// This model serves as a placeholder for multiple models, when the exact model
/// hasn't been immediately determined. At the time of active parameter recovery
/// the correct model is selected for the given set of trials
/// from among the constituent prototype models used to build \b this,
/// by calling the method selectModel().
/// Up to this time, \b this serves as a merged form of the models
/// so that all potential parameter trials will be included in the analysis.  The parameter recovery
/// for the output part of the model is currently limited, so the constituent models must all share
/// the same output model, and this part is \e not currently merged.
class ProtoModelMerged : public ProtoModel {
    vector<ProtoModel*> modellist;                              ///< Constituent models being merged
    void intersectEffects(const vector<EffectRecord>& efflist); ///< Fold EffectRecords into \b this model
    static void intersectRegisters(vector<VarnodeData>& regList1, const vector<VarnodeData>& regList2);

public:
    ProtoModelMerged(Architecture* g) : ProtoModel(g) {} ///< Constructor
    virtual ~ProtoModelMerged(void) {}                   ///< Destructor
    int4 numModels(void) const {
        return modellist.size();
    } ///< Get the number of constituent models
    ProtoModel* getModel(int4 i) const {
        return modellist[i];
    } ///< Get the i-th model
    void foldIn(ProtoModel* model);                     ///< Fold-in an additional prototype model
    ProtoModel* selectModel(ParamActive* active) const; ///< Select the best model given a set of trials
    virtual bool isMerged(void) const {
        return true;
    }
    virtual void decode(Decoder& decoder);
};

class Symbol;
class AliasChecker;

/// \brief A function parameter viewed as a name, data-type, and storage address
///
/// This is the base class, with derived classes determining what is backing up
/// the information, whether is it a formal Symbol or just internal storage.
/// Both input parameters and return values can be represented with this object.
class ProtoParameter {
public:
    ProtoParameter(void) {}                         ///< Constructor
    virtual ~ProtoParameter(void) {}                ///< Destructor
    virtual const string& getName(void) const = 0;  ///< Get the name of the parameter ("" for return value)
    virtual Datatype* getType(void) const = 0;      ///< Get the data-type associate with \b this
    virtual Address getAddress(void) const = 0;     ///< Get the storage address for \b this parameter
    virtual int4 getSize(void) const = 0;           ///< Get the number of bytes occupied by \b this parameter
    virtual bool isTypeLocked(void) const = 0;      ///< Is the parameter data-type locked
    virtual bool isNameLocked(void) const = 0;      ///< Is the parameter name locked
    virtual bool isSizeTypeLocked(void) const = 0;  ///< Is the size of the parameter locked
    virtual bool isThisPointer(void) const = 0;     ///< Is \b this the "this" pointer for a class method
    virtual bool isIndirectStorage(void) const = 0; ///< Is \b this really a pointer to the true parameter
    virtual bool isHiddenReturn(void) const = 0;    ///< Is \b this a pointer to storage for a return value
    virtual bool isNameUndefined(void) const = 0;   ///< Is the name of \b this parameter undefined
    virtual void setTypeLock(bool val) = 0;         ///< Toggle the lock on the data-type
    virtual void setNameLock(bool val) = 0;         ///< Toggle the lock on the name
    virtual void setThisPointer(bool val) = 0;      ///< Toggle whether \b this is the "this" pointer for a class method

    /// \brief Change (override) the data-type of a \e size-locked parameter.
    ///
    /// The original parameter must have a \e type-lock and TYPE_UNKNOWN data-type.
    /// The \e size-lock is preserved and \b this can be cleared back to its TYPE_UNKNOWN state.
    /// \param ct is the overriding data-type
    virtual void overrideSizeLockType(Datatype* ct) = 0;

    /// \brief Clear \b this parameter's data-type preserving any \e size-lock
    ///
    /// The data-type is converted to a TYPE_UNKNOWN of the same size
    /// \param factory is the TypeFactory that will construct the unknown data-type
    virtual void resetSizeLockType(TypeFactory* factory) = 0;

    virtual ProtoParameter* clone(void) const = 0; ///< Clone the parameter

    /// \brief Retrieve the formal Symbol associated with \b this parameter
    ///
    /// If there is no backing symbol an exception is thrown
    /// \return the backing Symbol object
    virtual Symbol* getSymbol(void) const = 0;

    /// \brief Compare storage location and data-type for equality
    ///
    /// \param op2 is the parameter to compare with \b this
    /// \return \b true if the parameters share a data-type and storage location
    bool operator==(const ProtoParameter& op2) const {
        if (getAddress() != op2.getAddress())
            return false;
        if (getType() != op2.getType())
            return false;
        return true;
    }

    /// \brief Compare storage location and data-type for inequality
    ///
    /// \param op2 is the parameter to compare with \b this
    /// \return \b true if the parameters do not share a data-type and storage location
    bool operator!=(const ProtoParameter& op2) const {
        return !(*this == op2);
    }
};

/// \brief A stand-alone parameter with no backing symbol
///
/// Name, data-type, and storage location is stored internally to the object.
/// This is suitable for return values, function pointer prototypes, or functions
/// that haven't been fully analyzed.
class ParameterBasic : public ProtoParameter {
    string name;    ///< The name of the parameter, "" for undefined or return value parameters
    Address addr;   ///< Storage address of the parameter
    Datatype* type; ///< Data-type of the parameter
    uint4 flags;    ///< Lock and other properties from ParameterPieces flags
public:
    ParameterBasic(const string& nm, const Address& ad, Datatype* tp, uint4 fl) {
        name = nm;
        addr = ad;
        type = tp;
        flags = fl;
    } ///< Construct from components
    ParameterBasic(Datatype* tp) {
        type = tp;
        flags = 0;
    } ///< Construct a \e void parameter
    virtual const string& getName(void) const {
        return name;
    }
    virtual Datatype* getType(void) const {
        return type;
    }
    virtual Address getAddress(void) const {
        return addr;
    }
    virtual int4 getSize(void) const {
        return type->getSize();
    }
    virtual bool isTypeLocked(void) const {
        return ((flags & ParameterPieces::typelock) != 0);
    }
    virtual bool isNameLocked(void) const {
        return ((flags & ParameterPieces::namelock) != 0);
    }
    virtual bool isSizeTypeLocked(void) const {
        return ((flags & ParameterPieces::sizelock) != 0);
    }
    virtual bool isThisPointer(void) const {
        return ((flags & ParameterPieces::isthis) != 0);
    }
    virtual bool isIndirectStorage(void) const {
        return ((flags & ParameterPieces::indirectstorage) != 0);
    }
    virtual bool isHiddenReturn(void) const {
        return ((flags & ParameterPieces::hiddenretparm) != 0);
    }
    virtual bool isNameUndefined(void) const {
        return (name.size() == 0);
    }
    virtual void setTypeLock(bool val);
    virtual void setNameLock(bool val);
    virtual void setThisPointer(bool val);
    virtual void overrideSizeLockType(Datatype* ct);
    virtual void resetSizeLockType(TypeFactory* factory);
    virtual ProtoParameter* clone(void) const;
    virtual Symbol* getSymbol(void) const {
        throw LowlevelError("Parameter is not a real symbol");
    }
};

/// \brief A collection parameter descriptions making up a function prototype
///
/// A unified interface for accessing descriptions of individual
/// parameters in a function prototype. Both input parameters and return values
/// are described.
class ProtoStore {
public:
    virtual ~ProtoStore(void) {} ///< Constructor

    /// \brief Establish name, data-type, storage of a specific input parameter
    ///
    /// This either allocates a new parameter or replaces the existing one at the
    /// specified input slot.  If there is a backing symbol table, a Symbol is
    /// created or modified.
    /// \param i is the specified input slot
    /// \param nm is the (optional) name of the parameter
    /// \param pieces holds the raw storage address and data-type to set
    /// \return the new/modified ProtoParameter
    virtual ProtoParameter* setInput(int4 i, const string& nm, const ParameterPieces& pieces) = 0;

    /// \brief Clear the input parameter at the specified slot
    ///
    /// The parameter is excised, any following parameters are shifted to fill its spot.
    /// If there is a backing Symbol, it is removed from the SymbolTable
    /// \param i is the specified parameter slot to remove
    virtual void clearInput(int4 i) = 0;

    virtual void clearAllInputs(void) = 0;        ///< Clear all input parameters (and any backing symbols)
    virtual int4 getNumInputs(void) const = 0;    ///< Get the number of input parameters for \b this prototype
    virtual ProtoParameter* getInput(int4 i) = 0; ///< Get the i-th input parameter (or NULL if it doesn't exist)

    /// \brief Establish the data-type and storage of the return value
    ///
    /// This either allocates a new parameter or replaces the existing one.
    /// A \e void return value can be specified with an \e invalid address and TYPE_VOID data-type.
    /// \param piece holds the raw storage address and data-type to set
    /// \return the new/modified ProtoParameter
    virtual ProtoParameter* setOutput(const ParameterPieces& piece) = 0;

    virtual void clearOutput(void) = 0;          ///< Clear the return value to TYPE_VOID
    virtual ProtoParameter* getOutput(void) = 0; ///< Get the return-value description
    virtual ProtoStore* clone(void) const = 0;   ///< Clone the entire collection of parameter descriptions

    /// \brief Encode any parameters that are not backed by symbols to a stream
    ///
    /// Symbols are stored elsewhere, so symbol backed parameters are not serialized.
    /// If there are any internal parameters an \<internallist> element is emitted.
    /// \param encoder is the stream encoder
    virtual void encode(Encoder& encoder) const = 0;

    /// \brief Restore any internal parameter descriptions from a stream
    ///
    /// Parse an \<internallist> element containing \<param> and \<retparam> child elements.
    /// \param decoder is the stream decoder
    /// \param model is prototype model for determining storage for unassigned parameters
    virtual void decode(Decoder& decoder, ProtoModel* model) = 0;
};

/// \brief A parameter with a formal backing Symbol
///
/// Input parameters generally have a symbol associated with them.
/// This class holds a reference to the Symbol object and pulls the relevant
/// parameter information off of it.
class ParameterSymbol : public ProtoParameter {
    friend class ProtoStoreSymbol;
    Symbol* sym; ///< Backing Symbol for \b this parameter
public:
    ParameterSymbol(void) {
        sym = (Symbol*)0;
    } ///< Constructor
    virtual const string& getName(void) const;
    virtual Datatype* getType(void) const;
    virtual Address getAddress(void) const;
    virtual int4 getSize(void) const;
    virtual bool isTypeLocked(void) const;
    virtual bool isNameLocked(void) const;
    virtual bool isSizeTypeLocked(void) const;
    virtual bool isThisPointer(void) const;
    virtual bool isIndirectStorage(void) const;
    /// Returns whether the backing symbol represents the function's hidden return value.
    virtual bool isHiddenReturn(void) const {
        return sym->isHiddenReturn();
    }
    /// Returns whether the backing symbol's generated name is undefined.
    virtual bool isNameUndefined(void) const {
        return sym->isNameUndefined();
    }
    virtual void setTypeLock(bool val);
    virtual void setNameLock(bool val);
    virtual void setThisPointer(bool val);
    virtual void overrideSizeLockType(Datatype* ct);
    virtual void resetSizeLockType(TypeFactory* factory);
    virtual ProtoParameter* clone(void) const;
    virtual Symbol* getSymbol(void) const;
};

/// \brief A collection of parameter descriptions backed by Symbol information
///
/// Input parameters are determined by symbols a function Scope
/// (category 0).  Information about the return-value is stored internally.
/// ProtoParameter objects are constructed on the fly as requested and cached.
class ProtoStoreSymbol : public ProtoStore {
    Scope* scope;                    ///< Backing Scope for input parameters
    Address restricted_usepoint;     ///< A usepoint reference for storage locations (usually function entry -1)
    vector<ProtoParameter*> inparam; ///< Cache of allocated input parameters
    ProtoParameter* outparam;        ///< The return-value parameter
    ParameterSymbol* getSymbolBacked(int4 i); ///< Fetch or allocate the parameter for the indicated slot
public:
    ProtoStoreSymbol(Scope* sc, const Address& usepoint); ///< Constructor
    virtual ~ProtoStoreSymbol(void);
    virtual ProtoParameter* setInput(int4 i, const string& nm, const ParameterPieces& pieces);
    virtual void clearInput(int4 i);
    virtual void clearAllInputs(void);
    virtual int4 getNumInputs(void) const;
    virtual ProtoParameter* getInput(int4 i);
    virtual ProtoParameter* setOutput(const ParameterPieces& piece);
    virtual void clearOutput(void);
    virtual ProtoParameter* getOutput(void);
    virtual ProtoStore* clone(void) const;
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder, ProtoModel* model);
};

/// \brief A collection of parameter descriptions without backing symbols
///
/// Parameter descriptions are stored internally to the object and are not
/// mirrored by a symbol table.
class ProtoStoreInternal : public ProtoStore {
    Datatype* voidtype;              ///< Cached reference to the \b void data-type
    vector<ProtoParameter*> inparam; ///< Descriptions of input parameters
    ProtoParameter* outparam;        ///< Description of the return value
public:
    ProtoStoreInternal(Datatype* vt); ///< Constructor
    virtual ~ProtoStoreInternal(void);
    virtual ProtoParameter* setInput(int4 i, const string& nm, const ParameterPieces& pieces);
    virtual void clearInput(int4 i);
    virtual void clearAllInputs(void);
    virtual int4 getNumInputs(void) const;
    virtual ProtoParameter* getInput(int4 i);
    virtual ProtoParameter* setOutput(const ParameterPieces& piece);
    virtual void clearOutput(void);
    virtual ProtoParameter* getOutput(void);
    virtual ProtoStore* clone(void) const;
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder, ProtoModel* model);
};

/// \brief A \b function \b prototype
///
/// A description of the parameters and return value for a specific function.
/// Parameter descriptions include both source code features like \e name and \e data-type
/// but also give the storage location. Storage follows a specific parameter passing convention
/// (ProtoModel), although individual parameters may be customized.  The prototype describes
/// numerous properties related to calling the specific function:
///   - Side-effects on non-parameter storage locations (like save registers)
///   - P-code injection associated with the function (uponentry, uponreturn, callfixup)
///   - Additional bytes (\b extrapop) popped from the stack by the function
///   - Method flags (thiscall, is_constructor, is_destructor)
class FuncProto {
    enum {
        dotdotdot = 1,             ///< Set if \b this prototype takes variable arguments (varargs)
        voidinputlock = 2,         ///< Set if \b this prototype takes no inputs and is locked
        modellock = 4,             ///< Set if the PrototypeModel is locked for \b this prototype
        is_inline = 8,             ///< Should \b this be inlined (within calling function) by decompiler
        no_return = 16,            ///< Function does not return
        paramshift_applied = 32,   ///< paramshift parameters have been added and removed
        error_inputparam = 64,     ///< Set if the input parameters are not properly represented
        error_outputparam = 128,   ///< Set if the return value(s) are not properly represented
        custom_storage = 256,      ///< Parameter storage is custom (not derived from ProtoModel)
        is_constructor = 0x200,    ///< Function is an (object-oriented) constructor
        is_destructor = 0x400,     ///< Function is an (object-oriented) destructor
        has_thisptr = 0x800,       ///< Function is a method with a 'this' pointer as an argument
        is_override = 0x1000,      ///< Set if \b this prototype is created to override a single call site
        auto_killedbycall = 0x2000 ///< Potential output storage should always be considered \e killed \e by \e call
    };
    ProtoModel* model;               ///< Model of for \b this prototype
    ProtoStore* store;               ///< Storage interface for parameters
    int4 extrapop;                   ///< Extra bytes popped from stack
    uint4 flags;                     ///< Boolean properties of the function prototype
    vector<EffectRecord> effectlist; ///< Side-effects associated with non-parameter storage locations
    vector<VarnodeData> likelytrash; ///< Locations that may contain \e trash values
    int4 injectid;                   ///< (If non-negative) id of p-code snippet that should replace this function
    int4 returnBytesConsumed;        ///< Number of bytes of return value that are consumed by callers (0 = all bytes)
    void updateThisPointer(void);    ///< Make sure any "this" parameter is properly marked
    void encodeEffect(Encoder& encoder) const;      ///< Encode any overriding EffectRecords to stream
    void encodeLikelyTrash(Encoder& encoder) const; ///< Encode any overriding likelytrash registers to stream
    void decodeEffect(void);                        ///< Merge in any EffectRecord overrides
    void decodeLikelyTrash(void);                   ///< Merge in any \e likelytrash overrides
protected:
    void paramShift(int4 paramshift); ///< Add parameters to the front of the input parameter list
    bool isParamshiftApplied(void) const {
        return ((flags & paramshift_applied) != 0);
    } ///< Has a parameter shift been applied
    /// \brief Toggle whether a parameter shift has been applied
    void setParamshiftApplied(bool val) {
        flags = val ? (flags | paramshift_applied) : (flags & ~((uint4)paramshift_applied));
    }

public:
    FuncProto(void);  ///< Constructor
    ~FuncProto(void); ///< Destructor
    Architecture* getArch(void) const {
        return model->getArch();
    } ///< Get the Architecture owning \b this
    void copy(const FuncProto& op2);               ///< Copy another function prototype
    void copyFlowEffects(const FuncProto& op2);    ///< Copy properties that affect data-flow
    void getPieces(PrototypePieces& pieces) const; ///< Get the raw pieces of the prototype
    void setPieces(const PrototypePieces& pieces); ///< Set \b this prototype based on raw pieces
    void setCustomPieces(const PrototypePieces& pieces, const vector<ParameterPieces>& storage);
    ///< Set provider-supplied types and explicit storage without model assignment
    void setScope(Scope* s, const Address& startpoint); ///< Set a backing symbol Scope for \b this
    void setInternal(ProtoModel* m, Datatype* vt);      ///< Set internal backing storage for \b this
    void setModel(ProtoModel* m);                       ///< Set the prototype model for \b this
    bool hasModel(void) const {
        return (model != (ProtoModel*)0);
    } ///< Does \b this prototype have a model

    bool hasMatchingModel(const ProtoModel* op2) const {
        return (model == op2);
    } ///< Does \b this use the given model
    const string& getModelName(void) const {
        return model->getName();
    } ///< Get the prototype model name
    int4 getModelExtraPop(void) const {
        return model->getExtraPop();
    } ///< Get the \e extrapop of the prototype model
    bool isModelUnknown(void) const {
        return model->isUnknown();
    } ///< Return \b true if the prototype model is \e unknown
    bool printModelInDecl(void) const {
        return model->printInDecl();
    } ///< Return \b true if the name should be printed in declarations

    bool isInputLocked(void) const; ///< Are input data-types locked
    bool isOutputLocked(void) const {
        return store->getOutput()->isTypeLocked();
    } ///< Is the output data-type locked
    bool isModelLocked(void) const {
        return ((flags & modellock) != 0);
    } ///< Is the prototype model for \b this locked
    bool hasCustomStorage(void) const {
        return ((flags & custom_storage) != 0);
    } ///< Is \b this a "custom" function prototype
    void setInputLock(bool val);  ///< Toggle the data-type lock on input parameters
    void setOutputLock(bool val); ///< Toggle the data-type lock on the return value

    /// \brief Toggle the lock on the prototype model for \b this.
    ///
    /// The prototype model can be locked while still leaving parameters unlocked. Parameter
    /// recovery will follow the rules of the locked model.
    /// \param val is \b true to indicate a lock, \b false for unlocked
    void setModelLock(bool val) {
        flags = val ? (flags | modellock) : (flags & ~((uint4)modellock));
    }

    /// Toggle whether parameter and return storage was supplied explicitly.
    void setCustomStorage(bool val) {
        flags = val ? (flags | custom_storage) : (flags & ~((uint4)custom_storage));
    }
    /// Clear ABI placement errors after an external provider has supplied storage.
    void clearProviderErrors(void) {
        flags &= ~((uint4)(error_inputparam | error_outputparam));
    }

    bool isInline(void) const {
        return ((flags & is_inline) != 0);
    } ///< Does this function get \e in-lined during decompilation.

    /// \brief Toggle the \e in-line setting for functions with \b this prototype
    ///
    /// In-lining can be based on a \e call-fixup, or the full body of the function can be in-lined.
    /// \param val is \b true if in-lining should be performed.
    void setInline(bool val) {
        flags = val ? (flags | is_inline) : (flags & ~((uint4)is_inline));
    }

    /// \brief Get the injection id associated with \b this.
    ///
    /// A non-negative id indicates a \e call-fixup is used to in-line function's with \b this prototype.
    /// \return the id value corresponding to the specific call-fixup or -1 if there is no call-fixup
    int4 getInjectId(void) const {
        return injectid;
    }

    /// \brief Get an estimate of the number of bytes consumed by callers of \b this prototype.
    ///
    /// A value of 0 means \e all possible bytes of the storage location are consumed.
    /// \return the number of bytes or 0
    int4 getReturnBytesConsumed(void) const {
        return returnBytesConsumed;
    }

    bool setReturnBytesConsumed(int4 val); ///< Set the number of bytes consumed by callers of \b this

    /// \brief Does a function with \b this prototype never return
    bool isNoReturn(void) const {
        return ((flags & no_return) != 0);
    }

    /// \brief Toggle the \e no-return setting for functions with \b this prototype
    ///
    /// \param val is \b true to treat the function as never returning
    void setNoReturn(bool val) {
        flags = val ? (flags | no_return) : (flags & ~((uint4)no_return));
    }

    /// \brief Is \b this a prototype for a class method, taking a \e this pointer.
    bool hasThisPointer(void) const {
        return ((flags & has_thisptr) != 0);
    }

    /// \brief Is \b this prototype for a class constructor method
    bool isConstructor(void) const {
        return ((flags & is_constructor) != 0);
    }

    /// \brief Toggle whether \b this prototype is a \e constructor method
    ///
    /// \param val is \b true if \b this is a constructor, \b false otherwise
    void setConstructor(bool val) {
        flags = val ? (flags | is_constructor) : (flags & ~((uint4)is_constructor));
    }

    /// \brief Is \b this prototype for a class destructor method
    bool isDestructor(void) const {
        return ((flags & is_destructor) != 0);
    }

    /// \brief Toggle whether \b this prototype is a \e destructor method
    ///
    /// \param val is \b true if \b this is a destructor
    void setDestructor(bool val) {
        flags = val ? (flags | is_destructor) : (flags & ~((uint4)is_destructor));
    }

    /// \brief Has \b this prototype been marked as having an incorrect input parameter descriptions
    bool hasInputErrors(void) const {
        return ((flags & error_inputparam) != 0);
    }

    /// \brief Has \b this prototype been marked as having an incorrect return value description
    bool hasOutputErrors(void) const {
        return ((flags & error_outputparam) != 0);
    }

    /// \brief Toggle the input error setting for \b this prototype
    ///
    /// \param val is \b true if input parameters should be marked as in error
    void setInputErrors(bool val) {
        flags = val ? (flags | error_inputparam) : (flags & ~((uint4)error_inputparam));
    }

    /// \brief Toggle the output error setting for \b this prototype
    ///
    /// \param val is \b true if return value should be marked as in error
    void setOutputErrors(bool val) {
        flags = val ? (flags | error_outputparam) : (flags & ~((uint4)error_outputparam));
    }

    int4 getExtraPop(void) const {
        return extrapop;
    } ///< Get the general \e extrapop setting for \b this prototype
    void setExtraPop(int4 ep) {
        extrapop = ep;
    } ///< Set the general \e extrapop for \b this prototype
    int4 getInjectUponEntry(void) const {
        return model->getInjectUponEntry();
    } ///< Get any \e upon-entry injection id (or -1)
    int4 getInjectUponReturn(void) const {
        return model->getInjectUponReturn();
    } ///< Get any \e upon-return injection id (or -1)
    void resolveExtraPop(void);

    void clearUnlockedInput(void);  ///< Clear input parameters that have not been locked
    void clearUnlockedOutput(void); ///< Clear the return value if it has not been locked
    void clearInput(void);          ///< Clear all input parameters regardless of lock
    void setInjectId(int4 id);      ///< Associate a given injection with \b this prototype
    void cancelInjectId(void);      ///< Turn-off any in-lining for this function

    void resolveModel(ParamActive* active);

    /// \brief Given a list of input \e trials, derive the most likely inputs for \b this prototype
    ///
    /// Trials are sorted and marked as \e used or not.
    /// \param active is the collection of Varnode input trials
    void deriveInputMap(ParamActive* active) const {
        model->deriveInputMap(active);
    }

    /// \brief Given a list of output \e trials, derive the most likely return value for \b this prototype
    ///
    /// One trial (at most) is marked \e used and moved to the front of the list
    /// \param active is the collection of output trials
    void deriveOutputMap(ParamActive* active) const {
        model->deriveOutputMap(active);
    }

    /// \brief Check if the given two input storage locations can represent a single logical parameter
    ///
    /// For \b this prototype, do the two (hi/lo) locations represent
    /// consecutive input parameter locations that can be replaced by a single logical parameter.
    /// \param hiaddr is the address of the most significant part of the value
    /// \param hisz is the size of the most significant part in bytes
    /// \param loaddr is the address of the least significant part of the value
    /// \param losz is the size of the least significant part in bytes
    /// \return \b true if the two pieces can be joined
    bool checkInputJoin(const Address& hiaddr, int4 hisz, const Address& loaddr, int4 losz) const {
        return model->checkInputJoin(hiaddr, hisz, loaddr, losz);
    }

    /// \brief Check if it makes sense to split a single storage location into two input parameters
    ///
    /// A storage location and split point is provided, implying two new storage locations. Does
    /// \b this prototype allow these locations to be considered separate parameters.
    /// \param loc is the starting address of provided storage location
    /// \param size is the size of the location in bytes
    /// \param splitpoint is the number of bytes to consider in the first (in address order) piece
    /// \return \b true if the storage location can be split
    bool checkInputSplit(const Address& loc, int4 size, int4 splitpoint) const {
        return model->checkInputSplit(loc, size, splitpoint);
    }

    void updateInputTypes(Funcdata& data, const vector<Datatype*>& typeList, ParamActive* activeinput);
    void updateOutputTypes(const vector<Varnode*>& triallist);
    void updateOutputNoTypes(const vector<Varnode*>& triallist, TypeFactory* factory);
    void updateAllTypes(const PrototypePieces& proto);
    ProtoParameter* getParam(int4 i) const {
        return store->getInput(i);
    } ///< Get the i-th input parameter
    void setParam(int4 i, const string& name, const ParameterPieces& piece) {
        store->setInput(i, name, piece);
    } ///< Set parameter storage directly
    void removeParam(int4 i) {
        store->clearInput(i);
    } ///< Remove the i-th input parameter
    int4 numParams(void) const {
        return store->getNumInputs();
    } ///< Get the number of input parameters
    ProtoParameter* getOutput(void) const {
        return store->getOutput();
    } ///< Get the return value
    void setOutput(const ParameterPieces& piece) {
        store->setOutput(piece);
    } ///< Set return value storage directly
    Datatype* getOutputType(void) const {
        return store->getOutput()->getType();
    } ///< Get the return value data-type
    const RangeList& getLocalRange(void) const {
        return model->getLocalRange();
    } ///< Get the range of potential local stack variables
    const RangeList& getParamRange(void) const {
        return model->getParamRange();
    } ///< Get the range of potential stack parameters
    bool isStackGrowsNegative(void) const {
        return model->isStackGrowsNegative();
    } ///< Return \b true if the stack grows toward smaller addresses
    bool isDotdotdot(void) const {
        return ((flags & dotdotdot) != 0);
    } ///< Return \b true if \b this takes a variable number of arguments
    void setDotdotdot(bool val) {
        flags = val ? (flags | dotdotdot) : (flags & ~((uint4)dotdotdot));
    } ///< Toggle whether \b this takes variable arguments
    bool isOverride(void) const {
        return ((flags & is_override) != 0);
    } ///< Return \b true if \b this is a call site override
    void setOverride(bool val) {
        flags = val ? (flags | is_override) : (flags & ~((uint4)is_override));
    } ///< Toggle whether \b this is a call site override
    uint4 hasEffect(const Address& addr, int4 size) const;
    vector<EffectRecord>::const_iterator effectBegin(void) const; ///< Get iterator to front of EffectRecord list
    vector<EffectRecord>::const_iterator effectEnd(void) const;   ///< Get iterator to end of EffectRecord list
    vector<VarnodeData>::const_iterator trashBegin(void) const;   ///< Get iterator to front of \e likelytrash list
    vector<VarnodeData>::const_iterator trashEnd(void) const;     ///< Get iterator to end of \e likelytrash list
    vector<VarnodeData>::const_iterator internalBegin(void) const {
        return model->internalBegin();
    } ///< Get iterator to front of \e internalstorage list
    vector<VarnodeData>::const_iterator internalEnd(void) const {
        return model->internalEnd();
    } ///< Get iterator to end of \e internalstorage list
    int4 characterizeAsInputParam(const Address& addr, int4 size) const;
    int4 characterizeAsOutput(const Address& addr, int4 size) const;
    bool possibleInputParam(const Address& addr, int4 size) const;
    bool possibleOutputParam(const Address& addr, int4 size) const;

    /// \brief Return the maximum heritage delay across all possible input parameters
    ///
    /// Depending on the address space, data-flow for a parameter may not be available until
    /// extra transform passes have completed. This method returns the number of passes
    /// that must occur before we can guarantee that all parameters have data-flow info.
    /// \return the maximum number of passes across all input parameters in \b this prototype
    int4 getMaxInputDelay(void) const {
        return model->getMaxInputDelay();
    }

    /// \brief Return the maximum heritage delay across all possible return values
    ///
    /// Depending on the address space, data-flow for a parameter may not be available until
    /// extra transform passes have completed. This method returns the number of passes
    /// that must occur before we can guarantee that any return value has data-flow info.
    /// \return the maximum number of passes across all output parameters in \b this prototype
    int4 getMaxOutputDelay(void) const {
        return model->getMaxOutputDelay();
    }

    bool unjustifiedInputParam(const Address& addr, int4 size, VarnodeData& res) const;

    /// \brief Get the type of extension and containing input parameter for the given storage
    ///
    /// If the given storage is properly contained within a normal parameter and the model
    /// typically extends a small value into the full container, pass back the full container
    /// and the type of extension.
    /// \param addr is the starting address of the given storage
    /// \param size is the number of bytes in the given storage
    /// \param res is the parameter storage to pass back
    /// \return the extension operator (INT_ZEXT INT_SEXT) or INT_COPY if there is no extension.
    /// INT_PIECE indicates the extension is determined by the specific prototype.
    OpCode assumedInputExtension(const Address& addr, int4 size, VarnodeData& res) const {
        return model->assumedInputExtension(addr, size, res);
    }

    /// \brief Get the type of extension and containing return value location for the given storage
    ///
    /// If the given storage is properly contained within a normal return value location and the model
    /// typically extends a small value into the full container, pass back the full container
    /// and the type of extension.
    /// \param addr is the starting address of the given storage
    /// \param size is the number of bytes in the given storage
    /// \param res is the parameter storage to pass back
    /// \return the extension operator (INT_ZEXT INT_SEXT) or INT_COPY if there is no extension.
    /// INT_PIECE indicates the extension is determined by the specific prototype.
    OpCode assumedOutputExtension(const Address& addr, int4 size, VarnodeData& res) const {
        return model->assumedOutputExtension(addr, size, res);
    }

    /// \brief Pass-back the biggest potential input parameter contained within the given range
    bool getBiggestContainedInputParam(const Address& loc, int4 size, VarnodeData& res) const;

    /// \brief Pass-back the biggest potential output storage location contained within the given range
    bool getBiggestContainedOutput(const Address& loc, int4 size, VarnodeData& res) const;

    Address getThisPointerStorage(Datatype* dt); ///< Get the storage location associated with the "this" pointer

    bool isCompatible(const FuncProto& op2) const;
    AddrSpace* getSpacebase(void) const {
        return model->getSpacebase();
    } ///< Get the \e stack address space
    void printRaw(const string& funcname, ostream& s) const;

    /// \brief Get the comparable properties of \b this prototype
    ///
    /// Get properties not including locking, error, and inlining flags.
    /// \return the active set of flags for \b this prototype
    uint4 getComparableFlags(void) const {
        return (flags & (dotdotdot | is_constructor | is_destructor | has_thisptr));
    }

    bool isAutoKilledByCall(void) const; ///< Is a potential output automatically considered \e killed \e by \e call

    void encode(Encoder& encoder) const;
    void decode(Decoder& decoder, Architecture* glb);
};

class Funcdata;

/// \brief A class for analyzing parameters to a sub-function call
///
/// This can be viewed as a function prototype that evolves over the course of
/// analysis. It derives off of FuncProto and includes facilities for analyzing
/// data-flow for parameter information. This is the high-level object managing
/// the examination of data-flow to recover a working prototype (ParamActive),
/// holding a stack-pointer placeholder to facilitate stack analysis, and deciding
/// on the working \e extrapop for the CALL.
///
/// A \b stack-pointer \b placeholder is a temporary Varnode in the input operands
/// of the CALL or CALLIND that is defined by a LOAD from the stack-pointer. By examining
/// the pointer, the exact value of the stack-pointer (relative to its incoming value) can
/// be computed at the point of the CALL.  The temporary can arise naturally if stack
/// parameters are a possibility, otherwise a placeholder temporary is artificially
/// inserted into the CALL input.  At the time heritage of the stack space is computed,
/// the placeholder is examined to read off the active stack-pointer offset for the CALL
/// and the placeholder is removed.
class FuncCallSpecs : public FuncProto {
    PcodeOp* op;                       ///< Pointer to CALL or CALLIND instruction
    string name;                       ///< Name of function if present
    Address entryaddress;              ///< First executing address of function
    Funcdata* fd;                      ///< The Funcdata object for the called function (if known)
    int4 effective_extrapop;           ///< Working extrapop for the CALL
    uintb stackoffset;                 ///< Relative offset of stack-pointer at time of this call
    int4 stackPlaceholderSlot;         ///< Slot containing temporary stack tracing placeholder (-1 means unused)
    int4 paramshift;                   ///< Number of input parameters to ignore before prototype
    int4 matchCallCount;               ///< Number of calls to this sub-function within the calling function
    ParamActive activeinput;           ///< Info for recovering input parameters
    ParamActive activeoutput;          ///< Info for recovering output parameters
    mutable vector<int4> inputConsume; ///< Number of bytes consumed by sub-function, for each input parameter
    bool isinputactive;                ///< Are we actively trying to recover input parameters
    bool isoutputactive;               ///< Are we actively trying to recover output parameters
    bool isbadjumptable;               ///< Was the call originally a jump-table we couldn't recover
    bool isstackoutputlock;            ///< Do we have a locked output on the stack
    Varnode* getSpacebaseRelative(void) const; ///< Get the active stack-pointer Varnode at \b this call site
    Varnode* buildParam(Funcdata& data, Varnode* vn, ProtoParameter* param, Varnode* stackref);
    int4 transferLockedInputParam(ProtoParameter* param);
    void transferLockedOutputParam(ProtoParameter* param, vector<Varnode*>& newoutput);
    bool transferLockedInput(vector<Varnode*>& newinput, const FuncProto& source);
    bool transferLockedOutput(vector<Varnode*>& newoutput, const FuncProto& source);
    void commitNewInputs(Funcdata& data, vector<Varnode*>& newinput);
    void commitNewOutputs(Funcdata& data, vector<Varnode*>& newoutput);
    void collectOutputTrialVarnodes(vector<Varnode*>& trialvn);
    void setStackPlaceholderSlot(int4 slot) {
        stackPlaceholderSlot = slot;
        if (isinputactive)
            activeinput.setPlaceholderSlot();
    } ///< Set the slot of the stack-pointer placeholder
    void clearStackPlaceholderSlot(void) {
        stackPlaceholderSlot = -1;
        if (isinputactive)
            activeinput.freePlaceholderSlot();
    } ///< Release the stack-pointer placeholder
public:
    enum {
        offset_unknown = 0xBADBEEF ///< "Magic" stack offset indicating the offset is unknown
    };
    FuncCallSpecs(PcodeOp* call_op); ///< Construct based on CALL or CALLIND
    /// Constructs a call specification from a stable target without inspecting a prior process's annotation Varnode.
    /// @param call_op Fresh CALL or CALLIND operation in the graph being restored.
    /// @param target Stable code address for a direct target, or an invalid address for an indirect call.
    FuncCallSpecs(PcodeOp* call_op, const Address& target);
    void setAddress(const Address& addr) {
        entryaddress = addr;
    } ///< Set (override) the callee's entry address
    PcodeOp* getOp(void) const {
        return op;
    } ///< Get the CALL or CALLIND corresponding to \b this
    Funcdata* getFuncdata(void) const {
        return fd;
    } ///< Get the Funcdata object associated with the called function
    void setFuncdata(Funcdata* f);              ///< Set the Funcdata object associated with the called function
    FuncCallSpecs* clone(PcodeOp* newop) const; ///< Clone \b this given the mirrored p-code CALL
    const string& getName(void) const {
        return name;
    } ///< Get the function name associated with the callee
    const Address& getEntryAddress(void) const {
        return entryaddress;
    } ///< Get the entry address of the callee
    void setEffectiveExtraPop(int4 epop) {
        effective_extrapop = epop;
    } ///< Set the specific \e extrapop associate with \b this call site
    int4 getEffectiveExtraPop(void) const {
        return effective_extrapop;
    } ///< Get the specific \e extrapop associate with \b this call site
    uintb getSpacebaseOffset(void) const {
        return stackoffset;
    } ///< Get the stack-pointer relative offset at the point of \b this call site
    void setParamshift(int4 val) {
        paramshift = val;
    } ///< Set a parameter shift for this call site
    int4 getParamshift(void) const {
        return paramshift;
    } ///< Get the parameter shift for this call site
    int4 getMatchCallCount(void) const {
        return matchCallCount;
    } ///< Get the number of calls the caller makes to \b this sub-function
    int4 getStackPlaceholderSlot(void) const {
        return stackPlaceholderSlot;
    } ///< Get the slot of the stack-pointer placeholder

    void initActiveInput(void); ///< Turn on analysis recovering input parameters
    void clearActiveInput(void) {
        isinputactive = false;
    } ///< Turn off analysis recovering input parameters
    void initActiveOutput(void) {
        isoutputactive = true;
    } ///< Turn on analysis recovering the return value
    void clearActiveOutput(void) {
        isoutputactive = false;
    } ///< Turn off analysis recovering the return value
    bool isInputActive(void) const {
        return isinputactive;
    } ///< Return \b true if input parameter recovery analysis is active
    bool isOutputActive(void) const {
        return isoutputactive;
    } ///< Return \b true if return value recovery analysis is active
    void setBadJumpTable(bool val) {
        isbadjumptable = val;
    } ///< Toggle whether \b call site looked like an indirect jump
    bool isBadJumpTable(void) const {
        return isbadjumptable;
    } ///< Return \b true if \b this call site looked like an indirect jump
    void setStackOutputLock(bool val) {
        isstackoutputlock = val;
    } ///< Toggle whether output is locked and on the stack
    bool isStackOutputLock(void) const {
        return isstackoutputlock;
    } ///< Return \b true if return value is locked and on the stack
    ParamActive* getActiveInput(void) {
        return &activeinput;
    } ///< Get the analysis object for input parameter recovery
    ParamActive* getActiveOutput(void) {
        return &activeoutput;
    } ///< Get the analysis object for return value recovery

    bool checkInputJoin(int4 slot1, bool ishislot, Varnode* vn1, Varnode* vn2) const;
    void doInputJoin(int4 slot1, bool ishislot);
    bool lateRestriction(const FuncProto& restrictedProto, vector<Varnode*>& newinput, vector<Varnode*>& newoutput);
    void deindirect(Funcdata& data, Funcdata* newfd);
    void forceSet(Funcdata& data, const FuncProto& fp);
    void insertPcode(Funcdata& data);
    void createPlaceholder(Funcdata& data, AddrSpace* spacebase);
    void resolveSpacebaseRelative(Funcdata& data, Varnode* phvn);
    void abortSpacebaseRelative(Funcdata& data);
    void finalInputCheck(void);
    void checkInputTrialUse(Funcdata& data, AliasChecker& aliascheck);
    void checkOutputTrialUse(Funcdata& data, vector<Varnode*>& trialvn);
    void buildInputFromTrials(Funcdata& data);
    void buildOutputFromTrials(Funcdata& data, vector<Varnode*>& trialvn);
    /// Returns the consumed-byte estimate, or zero when no estimate is recorded for this input.
    int4 getInputBytesConsumed(int4 slot) const {
        if (slot >= inputConsume.size())
            return 0;
        return inputConsume[slot];
    }

    /// Narrows the consumed-byte estimate and reports whether it changed.
    bool setInputBytesConsumed(int4 slot, int4 val) const {
        while (inputConsume.size() <= slot)
            inputConsume.push_back(0);
        int4 oldVal = inputConsume[slot];
        if (oldVal == 0 || val < oldVal) {
            inputConsume[slot] = val;
            return true;
        }
        return false;
    }
    void paramshiftModifyStart(void);
    bool paramshiftModifyStop(Funcdata& data);
    uint4 hasEffectTranslate(const Address& addr, int4 size) const;
    static Varnode* findPreexistingWhole(Varnode* vn1, Varnode* vn2);

    /// \brief Convert FspecSpace addresses to the underlying FuncCallSpecs object
    ///
    /// \param addr is the given \e fspec address
    /// \return the FuncCallSpecs object
    static FuncCallSpecs* getFspecFromConst(const Address& addr) {
        return (FuncCallSpecs*)(uintp)addr.getOffset();
    }

    /// \brief Compare FuncCallSpecs by function entry address
    ///
    /// \param a is the first FuncCallSpecs to compare
    /// \param b is the second to compare
    /// \return \b true if the first should be ordered before the second
    static bool compareByEntryAddress(const FuncCallSpecs* a, const FuncCallSpecs* b) {
        return a->entryaddress < b->entryaddress;
    }
    static void countMatchingCalls(const vector<FuncCallSpecs*>& qlst);
};

/// Return the trial associated with the input Varnode to the associated p-code CALL or CALLIND.
/// We take into account the call address parameter (subtract 1) and if the index occurs \e after the
/// index holding the stackpointer placeholder, we subtract an additional 1.
/// \param slot is the input index of the input Varnode
/// \return the corresponding parameter trial
inline const ParamTrial& ParamActive::getTrialForInputVarnode(int4 slot) const {
    slot -= ((stackplaceholder < 0) || (slot < stackplaceholder)) ? 1 : 2;
    return trial[slot];
}

/// \brief Compare two EffectRecords by their start Address
///
/// \param op1 is the first record to compare
/// \param op2 is the other record to compare
/// \return \b true if \b this should be ordered before the other record
inline bool EffectRecord::compareByAddress(const EffectRecord& op1, const EffectRecord& op2) {
    if (op1.range.space != op2.range.space)
        return (op1.range.space->getIndex() < op2.range.space->getIndex());
    return (op1.range.offset < op2.range.offset);
}

inline bool EffectRecord::operator==(const EffectRecord& op2) const {
    if (range != op2.range)
        return false;
    return (type == op2.type);
}

inline bool EffectRecord::operator!=(const EffectRecord& op2) const {
    if (range != op2.range)
        return true;
    return (type != op2.type);
}

// Converted declaration source: merge_interface.cppm

/// \file merge.hh
/// \brief Utilities for merging low-level Varnodes into high-level variables

/// \brief Helper class associating a Varnode with the block where it is defined
///
/// This class explicitly stores a Varnode with the index of the BlockBasic that defines it.
/// If a Varnode does not have a defining PcodeOp it is assigned an index of 0.
/// This facilitates quicker sorting of Varnodes based on their defining block.
class BlockVarnode {
    int4 index;  ///< Index of BlockBasic defining Varnode
    Varnode* vn; ///< The Varnode itself
public:
    void set(Varnode* v); ///< Set \b this as representing the given Varnode
    bool operator<(const BlockVarnode& op2) const {
        return (index < op2.index);
    } ///< Comparator
    Varnode* getVarnode(void) const {
        return vn;
    } ///< Get the Varnode represented by \b this
    int4 getIndex(void) const {
        return index;
    } ///< Get the Varnode's defining block index
    static int4 findFront(int4 blocknum, const vector<BlockVarnode>& list);
};

class Funcdata;

/// \brief The set of CALL and STORE ops that might indirectly affect stack variables
///
/// Intersect tests between local address tied and non-address tied Varnodes need to check for
/// possible uses of aliases to the address tied Varnode.  This object is populated with the set of
/// PcodeOps through which any stack Varnode might be modified through an alias.  Given an intersection
/// of the Cover of an address tied Varnode and a PcodeOp in this set, affectsTest() can do
/// secondary testing of whether the Varnode is actually modified by the PcodeOp.
class StackAffectingOps : public PcodeOpSet {
    Funcdata& data; ///< The function containing these ops
public:
    StackAffectingOps(Funcdata& fd) : data(fd) {} ///< Constructor
    virtual void populate(void);
    virtual bool affectsTest(PcodeOp* op, Varnode* vn) const;
};

/// Aggregates merge decisions without retaining Varnode identities or Cover objects.
struct MergeStatistics final {
    /// Number of distinct HighVariable merge attempts, including cover-intersection rejections.
    std::uint64_t attempt_count{};
    /// Number of merge attempts that combined two distinct HighVariables.
    std::uint64_t success_count{};
    /// Number of speculative attempts that were rejected by a cover intersection.
    std::uint64_t speculative_intersection_rejection_count{};
    /// Number of required attempts that were rejected and required caller-side trimming or recovery.
    std::uint64_t required_intersection_rejection_count{};
    /// Number of successful speculative merges.
    std::uint64_t speculative_success_count{};
    /// Number of successful required merges.
    std::uint64_t required_success_count{};
    /// Number of COPY trims inserted to split reads when storage covers intersect.
    std::uint64_t split_count{};
};

/// \brief Class for merging low-level Varnodes into high-level HighVariables
///
/// As a node in Single Static Assignment (SSA) form, a Varnode has at most one defining
/// operation. To get a suitable notion of a single high-level variable (HighVariable) that
/// may be reassigned at multiple places in a single function, individual Varnode objects
/// can be \e merged into a HighVariable object. Varnode objects may be merged in this way
/// if there is no pairwise intersection between each Varnode's Cover, the ranges of code
/// where the Varnode holds its value.
///
/// For a given function, this class attempts to merge Varnodes using various strategies
/// and keeps track of Cover intersections to facilitate the process. Merge strategies break up
/// into two general categories: \b forced merges, and \b speculative merges. Forced merges
/// \e must happen, and extra Varnodes may be added to split up problematic covers to enforce it.
/// Forced merges include:
///    - Merging inputs and outputs of MULTIEQUAL and INDIRECT operations
///    - Merging Varnodes at global (persistent) storage locations
///    - Merging Varnodes at mapped stack locations
///
/// Speculative merges are attempted to reduce the overall number of variables defined by a
/// function, but any given merge attempt is abandoned if there are Cover intersections. No
/// modification is made to the data-flow to force the merge. Speculative merges include:
///   - Merging an input and output Varnode of a single p-code op
///   - Merging Varnodes that hold the same data-type
class Merge {
    Funcdata& data;                      ///< The function containing the Varnodes to be merged
    StackAffectingOps stackAffectingOps; ///< Set of CALL and STORE ops indirectly affecting stack variables
    HighIntersectTest testCache;         ///< Cached intersection tests
    vector<PcodeOp*> copyTrims;          ///< COPY ops inserted to facilitate merges
    vector<PcodeOp*> protoPartial;       ///< Roots of unmapped CONCAT trees
    /// Aggregate decisions exposed at meaningful action-group boundaries.
    MergeStatistics statistics_;
    static bool mergeTestRequired(HighVariable* high_out, HighVariable* high_in);
    static bool mergeTestAdjacent(HighVariable* high_out, HighVariable* high_in);
    static bool mergeTestSpeculative(HighVariable* high_out, HighVariable* high_in);
    static void mergeTestMust(Varnode* vn);
    static bool mergeTestBasic(Varnode* vn);
    static void findSingleCopy(HighVariable* high, vector<Varnode*>& singlelist);
    static bool compareHighByBlock(const HighVariable* a, const HighVariable* b);
    static bool compareCopyByInVarnode(PcodeOp* op1, PcodeOp* op2);
    static bool shadowedVarnode(const Varnode* vn);
    static void findAllIntoCopies(HighVariable* high, vector<PcodeOp*>& copyIns, bool filterTemps);
    void collectInputs(HighVariable* high, vector<PcodeOpNode>& oplist, PcodeOp* op);
    PcodeOp* allocateCopyTrim(Varnode* inVn, const Address& addr, PcodeOp* trimOp);
    void snipReads(Varnode* vn, list<PcodeOp*>& markedop);
    bool snipOutputInterference(PcodeOp* indop);
    void eliminateIntersect(Varnode* vn, const vector<BlockVarnode>& blocksort);
    void unifyAddress(VarnodeLocSet::const_iterator startiter, VarnodeLocSet::const_iterator enditer);
    void trimOpOutput(PcodeOp* op);
    void trimOpInput(PcodeOp* op, int4 slot);
    void mergeRangeMust(VarnodeLocSet::const_iterator startiter, VarnodeLocSet::const_iterator enditer);
    void mergeOp(PcodeOp* op);
    void mergeIndirect(PcodeOp* indop);
    void mergeLinear(vector<HighVariable*>& highvec);
    bool merge(HighVariable* high1, HighVariable* high2, bool isspeculative);
    bool checkCopyPair(HighVariable* high, PcodeOp* domOp, PcodeOp* subOp);
    void buildDominantCopy(HighVariable* high, vector<PcodeOp*>& copy, int4 pos, int4 size);
    void markRedundantCopies(HighVariable* high, vector<PcodeOp*>& copy, int4 pos, int4 size);
    void processHighDominantCopy(HighVariable* high);
    void processHighRedundantCopy(HighVariable* high);
    void groupPartialRoot(Varnode* vn);

public:
    Merge(Funcdata& fd)
        : data(fd), stackAffectingOps(fd), testCache(stackAffectingOps) {} ///< Construct given a specific function
    /// Copies bounded merge totals for action-stage attribution.
    /// @return Current merge, split, and intersection-rejection counts.
    [[nodiscard]] MergeStatistics statistics(void) const {
        return statistics_;
    }
    void clear(void);
    static void markImplied(Varnode* vn);
    bool inflateTest(Varnode* a, HighVariable* high);
    bool mergeTest(HighVariable* high, vector<HighVariable*>& tmplist);

    void mergeOpcode(OpCode opc);
    void mergeByDatatype(VarnodeLocSet::const_iterator startiter, VarnodeLocSet::const_iterator enditer);
    void mergeAddrTied(void);
    void mergeMarker(void);
    void groupPartials(void);
    void mergeAdjacent(void);
    void mergeMultiEntry(void);
    bool hideShadows(HighVariable* high);
    void processCopyTrims(void);
    void markInternalCopies(void);
    void registerProtoPartialRoot(Varnode* vn);
#ifdef MERGEMULTI_DEBUG
    void verifyHighCovers(void);
#endif
};

/// \brief Compare HighVariables by the blocks they cover
///
/// This comparator sorts, based on:
///   - Index of the first block containing cover for the HighVariable
///   - Address of the first instance
///   - Address of the defining p-code op
///   - Storage address
///
/// \param a is the first HighVariable to compare
/// \param b is the second HighVariable
/// \return \b true if the first HighVariable should be ordered before the second
inline bool Merge::compareHighByBlock(const HighVariable* a, const HighVariable* b) {
    int4 result = a->getCover().compareTo(b->getCover());
    if (result == 0) {
        Varnode* v1 = a->getInstance(0);
        Varnode* v2 = b->getInstance(0);

        if (v1->getAddr() == v2->getAddr()) {
            PcodeOp* def1 = v1->getDef();
            PcodeOp* def2 = v2->getDef();
            if (def1 == (PcodeOp*)0) {
                return def2 != (PcodeOp*)0;
            } else if (def2 == (PcodeOp*)0) {
                return false;
            }
            return (def1->getAddr() < def2->getAddr());
        }
        return (v1->getAddr() < v2->getAddr());
    }
    return (result < 0);
}

// Converted declaration source: unionresolve_interface.cppm

/// \brief A data-type \e resolved from an associated TypeUnion or TypeStruct
///
/// A \b parent refers to either:
///   1) A union
///   2) A structure that is an effective union (1 field filling the entire structure) OR
///   3) A pointer to a union/structure
///
/// This object represents a data-type that is resolved via analysis from the \b parent data-type.
/// The resolved data-type can be either:
///   1) A specific field of the parent (if the parent is not a pointer)
///   2) A pointer to a specific field of the underlying union/structure (if the parent is a pointer)
///   3) The parent data-type itself (either a pointer or not)
/// The \b fieldNum (if non-negative) selects a particular field of the underlying union/structure.
/// If the parent is a pointer, the resolution is a pointer to the field.
/// If the parent is not a pointer, the resolution is the field itself.
/// A \b fieldNum of -1 indicates that the parent data-type itself is the resolution.
class ResolvedUnion {
    friend class ScoreUnionFields;
    Datatype* resolve;  ///< The resolved data-type
    Datatype* baseType; ///< Union or Structure being resolved (pointers and partials stripped)
    int4 fieldNum;      ///< Index of field referenced by \b resolve
    bool lock;          ///< If \b true, resolution cannot be overridden
public:
    ResolvedUnion(Datatype* unresType); ///< Construct a data-type that resolves to itself
    ResolvedUnion(Datatype* unresType, int4 fldNum,
                  TypeFactory& typegrp);                   ///< Construct a resolution with a specific field number
    ResolvedUnion(const ResolvedUnion& op, Datatype* res); ///< Copy constructor with updated resolve data-type
    Datatype* getDatatype(void) const {
        return resolve;
    } ///< Get the resolved data-type
    Datatype* getBase(void) const {
        return baseType;
    } ///< Get the union or structure being referenced
    int4 getFieldNum(void) const {
        return fieldNum;
    } ///< Get the index of the resolved field or -1
    bool isLocked(void) const {
        return lock;
    } ///< Return \b true if the field resolution is locked
    bool update(const ResolvedUnion& op); ///< Update a resolution with a new data-type
    void setResolve(Datatype* res) {
        resolve = res;
    } ///< Update the resolution data-type (without changing field resolution)
    void setLock(bool val) {
        lock = val;
    } ///< Set whether \b this resolution is locked against overrides
};

/// \brief A data-flow edge to which a resolved data-type can be assigned
///
/// The edge is associated with the specific data-type that needs to be resolved,
/// which is typically a union or a pointer to a union.  The edge collapses different
/// kinds of pointers to the same base union.
class ResolveEdge {
    uint8 typeId;  ///< Id of base data-type being resolved
    uintm opTime;  ///< Id of PcodeOp edge
    int4 encoding; ///< Encoding of the slot and pointer-ness
public:
    ResolveEdge(const Datatype* unresType, const PcodeOp* op, int4 slot);   ///< Construct from components
    ResolveEdge(const Datatype* unresType, const Address& addr, int4 slot); ///< Construct address based resolve
    bool operator<(const ResolveEdge& op2) const;                           ///< Compare two edges
};

/// \brief Analyze data-flow to resolve which field of a union data-type is being accessed
///
/// A Varnode with a data-type that is either a union, a pointer to union, or a part of a union, can
/// be accessed in multiple ways.  Each individual read (or write) of the Varnode may be accessing either
/// a specific field of the union or accessing the union as a whole.  The particular access may not be
/// explicitly known but can sometimes be inferred from data-flow near the Varnode.  This class scores
/// all the possible fields of a data-type involving a union for a specific Varnode.
///
/// Because the answer may be different for different accesses, the Varnode must be specified as an
/// access \e edge, a PcodeOp and a \b slot.  A slot >= 0 indicates the index of a Varnode that is being read
/// by the PcodeOp, a slot == -1 indicates the output Varnode being written by the PcodeOp.
///
/// The result of scoring is returned as a ResolvedUnion record.
class ScoreUnionFields {
    /// \brief A trial data-type fitted to a specific place in the data-flow
    class Trial {
        friend class ScoreUnionFields;
        /// \brief An enumerator to distinguish how an individual trial follows data-flow
        enum dir_type {
            fit_down, ///< Only push the fit down \e with the data-flow
            fit_up    ///< Only push the fit up \e against the data-flow
        };
        Varnode* vn;        ///< The Varnode we are testing for data-type fit
        PcodeOp* op;        ///< The PcodeOp reading the Varnode (or null)
        int4 inslot;        ///< The slot reading the Varnode (or -1)
        dir_type direction; ///< Direction to push fit.  0=down 1=up
        int4 maxLength;     ///< Maximum byte offset that can be added to \b fitType as a pointer
        Datatype* fitType;  ///< The putative data-type of the Varnode
        int4 scoreIndex;    ///< The original field being scored by \b this trial
    public:
        /// \brief Construct a downward trial for a Varnode
        ///
        /// \param o is the PcodeOp reading the Varnode
        /// \param slot is the input slot being read
        /// \param ct is the trial data-type to fit
        /// \param index is the scoring index
        /// \param max is the biggest offset that can be added to this data-type as a pointer (or 0 if there is no
        /// known restriction)
        Trial(PcodeOp* o, int4 slot, Datatype* ct, int4 index, int4 max) {
            op = o;
            inslot = slot;
            direction = fit_down;
            fitType = ct;
            scoreIndex = index;
            vn = o->getIn(slot);
            maxLength = max;
        }

        /// \brief Construct an upward trial for a Varnode
        ///
        /// \param v is the Varnode to fit
        /// \param ct is the trial data-type to fit
        /// \param index is the scoring index
        /// \param max is the biggest offset that can be added to this data-type as a pointer (or 0 if there is no
        /// known restriction)
        Trial(Varnode* v, Datatype* ct, int4 index, int4 max) {
            vn = v;
            op = (PcodeOp*)0;
            inslot = -1;
            direction = fit_up;
            fitType = ct;
            scoreIndex = index;
            maxLength = max;
        }
    };

    /// \brief A mark accumulated when a given Varnode is visited with a specific field index
    class VisitMark {
        Varnode* vn; ///< Varnode reached by trial field
        int4 index;  ///< Index of the trial field
    public:
        VisitMark(Varnode* v, int4 i) {
            vn = v;
            index = i;
        } ///< Constructor

        /// \brief Compare two VisitMarks for use in a set container
        ///
        /// \param op2 is the other VisitMark being compared with \b this
        /// \return \b true if \b this should be ordered before \b op2
        bool operator<(const VisitMark& op2) const {
            if (vn != op2.vn)
                return (vn < op2.vn);
            return (index < op2.index);
        }
    };
    Funcdata& data;              ///< Function containing data-flow being scored
    TypeFactory& typegrp;        ///< The factory containing data-types
    vector<int4> scores;         ///< Score for each field, indexed by fieldNum + 1 (whole union is index=0)
    vector<Datatype*> fields;    ///< Field corresponding to each score
    set<VisitMark> visited;      ///< Places that have already been visited
    list<Trial> trialCurrent;    ///< Current trials being pushed
    list<Trial> trialNext;       ///< Next set of trials
    ResolvedUnion result;        ///< The best result
    int4 trialCount;             ///< Number of trials evaluated so far
    static const int4 maxPasses; ///< Maximum number of levels to score through
    static const int4 threshold; ///< Threshold of trials over which to cancel additional passes
    static const int4 maxTrials; ///< Maximum number of trials to evaluate
    bool testArrayArithmetic(PcodeOp* op,
                             int4 inslot); ///< Check if given PcodeOp is operating on array with union elements
    bool testSimpleCases(PcodeOp* op, int4 inslot,
                         Datatype* parent);                 ///< Preliminary checks before doing full scoring
    int4 scoreLockedType(Datatype* ct, Datatype* lockType); ///< Score trial data-type against a locked data-type
    int4 scoreParameter(Datatype* ct, const FuncProto* proto,
                        int4 paramSlot); ///< Score trial data-type against a parameter
    int4 scoreReturnType(Datatype* ct,
                         const FuncProto* proto); ///< Score trial data-type against return data-type of function
    Datatype* derefPointer(const Trial& trial, Varnode* vn,
                           int4& score); ///< Score trial as a pointer to LOAD/STORE
    void newTrialsDown(Varnode* vn, Datatype* ct, int4 scoreIndex,
                       int4 max); ///< Create new trials based an reads of given Varnode
    void newTrials(PcodeOp* op, int4 slot, Datatype* ct, int4 scoreIndex,
                   int4 max); ///< Create new trials based on given input slot
    void scoreTrialDown(const Trial& trial,
                        bool lastLevel);                   ///< Try to fit the given trial following data-flow down
    void scoreTrialUp(const Trial& trial, bool lastLevel); ///< Try to fit the given trial following data-flow up
    Datatype* scoreTruncation(Datatype* ct, Varnode* vn, int4 offset,
                              int4 scoreIndex); ///< Score a truncation in the data-flow
    void scoreConstantFit(const Trial& trial);  ///< Score trial data-type against a constant
    void runOneLevel(bool lastPass);            ///< Score all the current trials
    void computeBestIndex(void);                ///< Assuming scoring is complete, compute the best index
    void run(void);                             ///< Calculate best fitting field
public:
    ScoreUnionFields(Funcdata& fd, Datatype* parentType, PcodeOp* op, int4 slot);
    ScoreUnionFields(Funcdata& fd, TypeUnion* unionType, int4 offset, PcodeOp* op);
    ScoreUnionFields(Funcdata& fd, TypeUnion* unionType, int4 offset, PcodeOp* op, int4 slot);
    const ResolvedUnion& getResult(void) const {
        return result;
    } ///< Get the resulting best field resolution
};

/// \brief A collection of specific union data-type and how they resolve in a given context
///
/// Union resolutions are collected before a transform via addResolution(). Then afterwards Varnodes
/// can inherit the the same resolutions via the inheritResolution() methods.
/// Resolutions for multiple contexts can stored and retrieved by providing an id for the context
/// in the \b key parameter.
class ResolveCache {
    /// \brief A specific resolution of a union data-type
    class Record {
    public:
        Datatype* baseType; ///< The union or structure needing resolution (pointers and partials stripped)
        int4 fieldNum;      ///< Index of the specific resolution
        int4 key;           ///< Context key
        Record(int4 k, Datatype* dt, int4 fldNum) {
            baseType = dt;
            fieldNum = fldNum;
            key = k;
        } ///< Constructor
        bool match(int4 k, Datatype* dt) const {
            return (key == k && baseType == dt);
        } ///< Does the given data-type match \b this record
    };
    Funcdata& data;           ///< Function to which resolutions apply
    list<Record> resolveList; ///< List of known resolutions
public:
    ResolveCache(Funcdata& fd) : data(fd) {}                            ///< Constructor
    void addResolution(int4 key, Datatype* dt, PcodeOp* op, int4 slot); ///< Add a specific resolution to the cache
    Datatype* resolve(int4 key, Datatype* dt) const; ///< Look up the in context resolution for the given data-type
    void inheritResolution(int4 key, Datatype* dt, int4 off, Varnode* vn, PcodeOp* op, int4 slot) const;

    /// \brief Associate a cached resolution with a Varnode and its new read/write edge
    ///
    /// \param key is the context id
    /// \param vn is the new Varnode inheriting the resolution
    /// \param op is the PcodeOp reading/writing the Varnode
    /// \param slot is the read/write edge
    void inheritResolution(int4 key, Varnode* vn, PcodeOp* op, int4 slot) const {
        inheritResolution(key, vn->getType(), 0, vn, op, slot);
    }
};

/// Compare based on the data-type, the \b slot, and the PcodeOp's unique id.
/// \param op2 is the other edge to compare with \b this
/// \return \b true if \b this should be ordered before the other edge
inline bool ResolveEdge::operator<(const ResolveEdge& op2) const {
    if (typeId != op2.typeId)
        return (typeId < op2.typeId);
    if (encoding != op2.encoding)
        return (encoding < op2.encoding);
    return (opTime < op2.opTime);
}

// Converted declaration source: override_interface.cppm

class FuncCallSpecs; // Forward declaration

extern ElementId ELEM_DEADCODEDELAY;  ///< Marshaling element \<deadcodedelay>
extern ElementId ELEM_FLOW;           ///< Marshaling element \<flow>
extern ElementId ELEM_FORCEGOTO;      ///< Marshaling element \<forcegoto>
extern ElementId ELEM_CALLDEST;       ///< Marshaling element \<calldest>
extern ElementId ELEM_MULTISTAGEJUMP; ///< Marshaling element \<multistagejump>
extern ElementId ELEM_OVERRIDE;       ///< Marshaling element \<override>
extern ElementId ELEM_PROTOOVERRIDE;  ///< Marshaling element \<protooverride>

/// \brief A container of commands that override the decompiler's default behavior for a single function
///
/// Information about a particular function that can be overridden includes:
///   - sub-functions:  How they are called and where they call to
///   - jumptables:     Mark indirect jumps that need multistage analysis
///   - deadcode:       Details about how dead code is eliminated
///   - data-flow:      Override the interpretation of specific branch instructions
///
/// Commands exist independently of the main data-flow, control-flow, and symbol structures
/// and survive decompilation restart. A few analyses, mid transformation, insert a new command
/// to fix a problem that was discovered too late and then force a restart via Funcdata::setRestartPending()
///
/// The class accept new commands via the insert* methods. The decompiler applies them by
/// calling the apply* or get* methods.
class Override {
public:
    /// \brief Abstract class performing an override of p-code on an instruction
    ///
    /// Instances operate directly on raw p-code emitted for a single instruction,
    /// prior to incorporation in the syntax tree.
    class Record {
    public:
        virtual ~Record(void) {} ///< Destructor

        /// \brief Perform p-code modifications for the instruction at the given address
        ///
        /// \param addr is the given address of the instruction
        /// \param data is the function
        virtual void performOverride(const Address& addr, Funcdata& data) const = 0;

        /// \brief Encode \b this record to stream
        ///
        /// \param encoder is the stream
        /// \param addr is the address of the instruction the override applies to
        virtual void encode(Encoder& encoder, const Address& addr) const = 0;

        /// \brief Print a description of the override as a console message
        ///
        /// \param s is the stream to write to
        /// \param addr is the address \b this override applies to
        virtual void printRaw(ostream& s, const Address& addr) const = 0;

        static Record* allocateFlow(const string& name); ///< Return a corresponding flow override record
        static Record* allocateCallDest(const string& name,
                                        const Address& dest); ///< Return a corresponding call destination override
    };

    /// \brief Override a CALL, CALLIND, or RETURN to become a BRANCH or BRANCHIND
    class Branch : public Record {
    public:
        virtual void performOverride(const Address& addr, Funcdata& data) const;
        virtual void encode(Encoder& encoder, const Address& addr) const;
        virtual void printRaw(ostream& s, const Address& addr) const;
        static const string NAME; ///< Name of the branch override record
    };

    /// \brief Override a BRANCH, BRANCHIND, or RETURN to become a CALL or CALLIND operation
    class Call : public Record {
    public:
        virtual void performOverride(const Address& addr, Funcdata& data) const;
        virtual void encode(Encoder& encoder, const Address& addr) const;
        virtual void printRaw(ostream& s, const Address& addr) const;
        static const string NAME; ///< Name of the call override record
    };

    /// \brief Override a BRANCH, BRANCHIND, or RETURN to become a CALL or CALLIND, followed by a RETURN
    class CallReturn : public Record {
    public:
        virtual void performOverride(const Address& addr, Funcdata& data) const;
        virtual void encode(Encoder& encoder, const Address& addr) const;
        virtual void printRaw(ostream& s, const Address& addr) const;
        static const string NAME; ///< Name of the callreturn override record
    };

    /// \brief Override a BRANCHIND or CALLIND to become a RETURN
    class Return : public Record {
    public:
        virtual void performOverride(const Address& addr, Funcdata& data) const;
        virtual void encode(Encoder& encoder, const Address& addr) const;
        virtual void printRaw(ostream& s, const Address& addr) const;
        static const string NAME; ///< Name of the return override record
    };

    /// \brief Convert a CALLOTHER to a direct CALL
    class CallotherCall : public Record {
        Address callAddress; ///< Address of direct CALL
    public:
        CallotherCall(const Address& dest) : callAddress(dest) {} ///< Constructor
        virtual void performOverride(const Address& addr, Funcdata& data) const;
        virtual void encode(Encoder& encoder, const Address& addr) const;
        virtual void printRaw(ostream& s, const Address& addr) const;
        static const string NAME; ///< Name of the callother -> call override record
    };

    /// \brief Convert a CALLOTHER to a BRANCH
    class CallotherBranch : public Record {
        Address branchAddress; ///< Destination of BRANCH
    public:
        CallotherBranch(const Address& dest) : branchAddress(dest) {} ///< Constructor
        virtual void performOverride(const Address& addr, Funcdata& data) const;
        virtual void encode(Encoder& encoder, const Address& addr) const;
        virtual void printRaw(ostream& s, const Address& addr) const;
        static const string NAME; ///< Name of the callther -> branch override record
    };

    /// \brief Convert CALL or CALLIND into a CALL with a new destination address
    class CallCall : public Record {
        Address callAddress; ///< Address of (new) CALL
    public:
        CallCall(const Address& dest) : callAddress(dest) {} ///< Constructor
        virtual void performOverride(const Address& addr, Funcdata& data) const;
        virtual void encode(Encoder& encoder, const Address& addr) const;
        virtual void printRaw(ostream& s, const Address& addr) const;
        static const string NAME; ///< Name of the call -> call override record
    };

private:
    map<Address, Record*> pcodeover;    ///< Raw p-code overrides for instructions
    map<Address, Address> forcegoto;    ///< Force goto on jump at \b targetpc to \b destpc
    vector<int4> deadcodedelay;         ///< Delay count indexed by address space
    map<Address, Address> deindirect;   ///< Convert CALLIND into CALL with recovered direct \b addr
    map<Address, FuncProto*> protoover; ///< Override prototype at \b call-point
    vector<Address> multistagejump;     ///< Addresses of indirect jumps that need multistage recovery
    void clear(void);                   ///< Clear the entire set of overrides
    static string generateDeadcodeDelayMessage(int4 index, Architecture* glb);

public:
    ~Override(void) {
        clear();
    } ///< Destructor
    void insertForceGoto(const Address& targetpc, const Address& destpc);
    void insertDeadcodeDelay(AddrSpace* spc, int4 delay);
    bool hasDeadcodeDelay(AddrSpace* spc) const;
    void insertDeindirect(const Address& callPoint, const Address& directAddr);
    void insertProtoOverride(const Address& callpoint, FuncProto* p);
    void insertMultistageJump(const Address& addr);
    void insertFlowOverride(const Address& addr, const string& type);
    void insertDestinationOverride(const Address& addr, const Address& dest, const string& type);

    void applyPrototype(Funcdata& data, FuncCallSpecs& fspecs) const;
    void applyIndirect(Funcdata& data, FuncCallSpecs& fspecs) const;
    bool queryMultistageJumptable(const Address& addr) const;
    void applyDeadCodeDelay(Funcdata& data) const;
    void applyForceGoto(Funcdata& data) const;
    bool hasPCodeOverride(void) const {
        return (!pcodeover.empty());
    } ///< Are there any flow overrides
    const Record* getPCodeOverride(const Address& addr) const;
    void printRaw(ostream& s, Architecture* glb) const;
    void generateOverrideMessages(vector<string>& messagelist, Architecture* glb) const;
    void encode(Encoder& encoder, Architecture* glb) const;
    void decode(Decoder& decoder, Architecture* glb);
};

} // namespace ghidra
