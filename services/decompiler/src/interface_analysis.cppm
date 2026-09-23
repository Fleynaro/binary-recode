// Native decompiler analysis interface declarations and implementations.
export module recode.decompiler:analysis;
import std;
import :foundation;
import :serialization;
import :address;
import :pcode;
import :memory;
import :datatypes;
import :rendering;
import :dataflow;
import :prototypes;

export namespace ghidra {
// Converted declaration source: emulate_interface.cppm
#ifndef __EMULATE_HH__
#define __EMULATE_HH__

class Emulate; // Forward declaration

/// The aggregate retains only the generic p-code execution interface.

/// \brief A pcode-based emulator interface.
///
/// The interface expects that the underlying emulation engine operates on individual pcode
/// operations as its atomic operation.  The interface allows execution stepping through
/// individual pcode operations. The interface allows
/// querying of the \e current pcode op, the current machine address, and the rest of the
/// machine state.
class Emulate {
protected:
    bool emu_halted;                      ///< Set to \b true if the emulator is halted
    OpBehavior* currentBehave;            ///< Behavior of the next op to execute
    virtual void executeUnary(void) = 0;  ///< Execute a unary arithmetic/logical operation
    virtual void executeBinary(void) = 0; ///< Execute a binary arithmetic/logical operation
    virtual void executeLoad(void) = 0;   ///< Standard behavior for a p-code LOAD
    virtual void executeStore(void) = 0;  ///< Standard behavior for a p-code STORE

    /// \brief Standard behavior for a BRANCH
    ///
    /// This routine performs a standard p-code BRANCH operation on the memory state.
    /// This same routine is used for CBRANCH operations if the condition
    /// has evaluated to \b true.
    virtual void executeBranch(void) = 0;

    /// \brief Check if the conditional of a CBRANCH is \b true
    ///
    /// This routine only checks if the condition for a p-code CBRANCH is true.
    /// It does \e not perform the actual branch.
    /// \return the boolean state indicated by the condition
    virtual bool executeCbranch(void) = 0;
    virtual void executeBranchind(void) = 0;  ///< Standard behavior for a BRANCHIND
    virtual void executeCall(void) = 0;       ///< Standard behavior for a p-code CALL
    virtual void executeCallind(void) = 0;    ///< Standard behavior for a CALLIND
    virtual void executeCallother(void) = 0;  ///< Standard behavior for a user-defined p-code op
    virtual void executeMultiequal(void) = 0; ///< Standard behavior for a MULTIEQUAL (phi-node)
    virtual void executeIndirect(void) = 0;   ///< Standard behavior for an INDIRECT op
    virtual void executeSegmentOp(void) = 0;  ///< Behavior for a SEGMENTOP
    virtual void executeCpoolRef(void) = 0;   ///< Standard behavior for a CPOOLREF (constant pool reference) op
    virtual void executeNew(void) = 0;        ///< Standard behavior for (low-level) NEW op
    virtual void fallthruOp(void) = 0;        ///< Standard p-code fall-thru semantics
public:
    Emulate(void) {
        emu_halted = true;
        currentBehave = (OpBehavior*)0;
    } ///< generic emulator constructor
    virtual ~Emulate(void) {}
    void setHalt(bool val);                                  ///< Set the \e halt state of the emulator
    bool getHalt(void) const;                                ///< Get the \e halt state of the emulator
    virtual void setExecuteAddress(const Address& addr) = 0; ///< Set the address of the next instruction to emulate
    virtual Address getExecuteAddress(void) const = 0; ///< Get the address of the current instruction being executed
    void executeCurrentOp(void);                       ///< Do a single pcode op step
};

/// Applications and breakpoints can use this method and its companion getHalt() to
/// terminate and restart the main emulator loop as needed. The emulator itself makes no use
/// of this routine or the associated state variable \b emu_halted.
/// \param val is what the halt state of the emulator should be set to
inline void Emulate::setHalt(bool val)

{
    emu_halted = val;
}

/// Applications and breakpoints can use this method and its companion setHalt() to
/// terminate and restart the main emulator loop as needed.  The emulator itself makes no use
/// of this routine or the associated state variable \b emu_halted.
/// \return \b true if the emulator is in a "halted" state.
inline bool Emulate::getHalt(void) const

{
    return emu_halted;
}

/// \brief P-code emitter that dumps its raw Varnodes and PcodeOps to an in memory cache
///
/// This is used for emulation when full Varnode and PcodeOp objects aren't needed
class PcodeEmitCache : public PcodeEmit {
    vector<PcodeOpRaw*>& opcache;                       ///< The cache of current p-code ops
    vector<VarnodeData*>& varcache;                     ///< The cache of current varnodes
    const vector<OpBehavior*>& inst;                    ///< Array of behaviors for translating OpCode
    uintm uniq;                                         ///< Starting offset for defining temporaries in \e unique space
    VarnodeData* createVarnode(const VarnodeData* var); ///< Clone and cache a raw VarnodeData
public:
    PcodeEmitCache(vector<PcodeOpRaw*>& ocache, vector<VarnodeData*>& vcache, const vector<OpBehavior*>& in,
                   uintb uniqReserve); ///< Constructor
    virtual void dump(const Address& addr, OpCode opc, VarnodeData* outvar, VarnodeData* vars, int4 isize);
};

/** \page sleighAPIemulate The SLEIGH Emulator

  \section emu_overview Overview

  \b SLEIGH provides a framework for emulating the processors which have a specification written
   for them.  The key classes in this framework are:

   \b Key \b Classes
     - \ref MemoryState
     - \ref MemoryBank
     - \ref Emulate

  The MemoryState object holds the representation of registers and memory during emulation.  It
  understands the address spaces defined in the \b SLEIGH specification and how data is encoded
  in these spaces.  It also knows any register names defined by the specification, so these
  can be used to set or query the state of these registers naturally.

   The Emulate object serves as a basic execution engine.  Its main method is
  Emulate::executeCurrentOp()
  which executes a single pcode operation on the memory state. Methods exist for querying and setting the current
  execution address and examining the pcode op being executed.

  \section emu_membuild Building a Memory State

  Assuming the SLEIGH Translate object and the LoadImage object have already been built
  (see \ref sleighAPIbasic), the only required step left before instantiating an emulator
  is to create a MemoryState object.  The MemoryState object can be instantiated simply by
  passing the constructor the Translate object, but before it will work properly, you need
  to register individual MemoryBank objects with it, for each address space that might
  get used by the emulator.

  A MemoryBank is a representation of data stored in a single address space
  There are some choices for the type of MemoryBank associated with an address space.
  A MemoryImage is a read-only memory bank that gets its data from a LoadImage.  In order
  to make this writeable, or to create a writeable memory bank which starts with its bytes
  initialized to zero, you can use a MemoryHashOverlay or a MemoryPageOverlay.

  A MemoryHashOverlay overlays some other memory bank, such as a MemoryImage.  If you read
  from a location that hasn't been written to directly before, you get the data in the underlying
  memory bank.  But if you write to this overlay, the value is stored in a hash table, and
  subsequent reads will return this value.  Internally, the hashtable stores values in a \e preferred
  wordsize only on aligned addresses, but this is irrelevant to the interface. Unaligned requests
  are split up and handled transparently.

  A MemoryPageOverlay overlays another memory bank as well.  But it implements writes to the bank
  by caching memory \e pages.  Any write creates an aligned page to hold the new data.  The class
  takes care of loading and filling in pages as needed.

  Here is an example of instantiating a MemoryState and registering memory banks for a
  \e ram space which is initialized with the load image. The \e ram space is implemented
  with the MemoryPageOverlay, and the \e register space and the \e temporary space are implemented
  using the MemoryHashOverlay.

  \code
    void setupMemoryState(Translate &trans,LoadImage &loader) {
      // Set up memory state object
      MemoryImage loadmemory(trans.getDefaultCodeSpace(),8,4096,&loader);
      MemoryPageOverlay ramstate(trans.getDefaultCodeSpace(),8,4096,&loadmemory);
      MemoryHashOverlay registerstate(trans.getSpaceByName("register"),8,4096,4096,(MemoryBank *)0);
      MemoryHashOverlay tmpstate(trans.getUniqueSpace(),8,4096,4096,(MemoryBank *)0);

      MemoryState memstate(&trans);	// Instantiate the memory state object
      memstate.setMemoryBank(&ramstate);
      memstate.setMemoryBank(&registerstate);
      memstate.setMemoryBank(&tmpstate);
   }
  \endcode

  All the memory bank constructors need a preferred wordsize, which is most relevant to the hashtable
  implementation, and a page size, which is most relevant to the page implementation.  The hash
  overlays need an additional initializer specifying how big the hashtable should be.  The
  null pointers passed in, in place of a real memory bank, indicate that the memory bank is initialized
  with all zeroes. Once the memory banks are instantiated, they are registered with the memory state
  via the MemoryState::setMemoryBank() method.

  \section emu_breakpoints Breakpoints

  In order to provide behavior within the emulator beyond just what the core instruction emulation
  provides, the framework supports \b breakpoint classes.  A breakpoint is created by deriving a
   Legacy breakpoint callback examples are not part of this aggregate.  The remaining
   documentation covers
  the active memory and p-code interfaces.
  standard C library \e puts call an the x86 architecture.  When the
  breakpoint is invoked, a call to \e puts has just been made, so the stack pointer is pointing to the return
  address and the next 4 bytes on the stack are a pointer to the string being passed in.

  \code
     class PutsCallBack {
    public:
      virtual bool addressCallback(const Address &addr);
    };

    bool PutsCallBack::addressCallback(const Address &addr)

    {
      MemoryState *mem = emulate->getMemoryState();
      uint1 buffer[256];
      uint4 esp = mem->getValue("ESP");
      AddrSpace *ram = mem->getTranslate()->getSpaceByName("ram");

      uint4 param1 = mem->getValue(ram,esp+4,4);
      mem->getChunk(buffer,ram,param1,255);

      cout << (char *)&buffer << endl;

      uint4 returnaddr = mem->getValue(ram,esp,4);
      mem->setValue("ESP",esp+8);
      emulate->setExecuteAddress(Address(ram,returnaddr));

      return true;			// This replaces the indicated instruction
    }

  \endcode

  Notice that the callback retrieves the value of the stack pointer by name.  Using this
  value, the string pointer is retrieved, then the data for the actual string is retrieved.
  After dumping the string to standard out, the return address is recovered and the \e return
  instruction is emulated by explicitly setting the next execution address to be the return value.

  \section emu_finalsetup Running the Emulator
   The active emulator interface executes individual p-code operations.

  \code
    ...
    Sleigh trans(&loader,&context);    // Instantiate the translator
    ...
    MemoryState memstate(&trans);      // Instantiate the memory state
    ...
     Emulate emulator;  // Instantiate an implementation supplied by the caller

    // Set up the initial stack pointer
    memstate.setValue("ESP",0xbffffffc);
    emulator.setExecuteAddress(Address(trans.getDefaultCodeSpace(),0x1D00114));  // Initial execution address

    PutsCallBack putscallback;
     // Configure any caller-owned callbacks through its own adapter.

    AssemblyRaw assememit;
    for(;;) {
      Address addr = emulator.getExecuteAddress();
      trans.printAssembly(assememit,addr);
      emulator.executeInstruction();
    }

  \endcode

   Notice how the initial stack pointer and initial execute address is set up.  The execution method
  is called
  inside the loop, to actually run the emulator.  Notice that a disassembly of each instruction is printed after
  each step of the emulator.

  Other information can be examined from within this execution loop or in other tailored breakpoints.
  In particular, the Emulate::getCurrentOp() method can be used to retrieve the an instance
  of the currently executing pcode operation. From this starting point, you can examine the
  low-level objects:
    - PcodeOpRaw   and
    - VarnodeData
 */

#endif

// Converted declaration source: emulateutil_interface.cppm
#ifndef __EMULATEUTIL_HH__
#define __EMULATEUTIL_HH__

/// \brief Emulation based on (existing) PcodeOps and Varnodes.
///
/// This is still an abstract class.  It does most of the work of emulating
/// p-code using PcodeOp and Varnode objects (as opposed to PcodeOpRaw and VarnodeData).
/// This class leaves implementation of control-flow to the derived class. This class
/// implements most operations by going through new virtual methods:
///    - getVarnodeValue()
///    - setVarnodeValue()
///    - getLoadImageValue()
///
/// The default executeLoad() implementation pulls values from the underlying LoadImage
/// object. The following p-code ops are provided \e NULL implementations, as some tasks
/// don't need hard emulation of them:
///   - STORE
///   - CPOOLREF
///   - NEW
class EmulatePcodeOp : public Emulate {
protected:
    Architecture* glb;  ///< The underlying Architecture for the program being emulated
    PcodeOp* currentOp; ///< Current PcodeOp being executed
    PcodeOp* lastOp;    ///< Last PcodeOp that was executed

    /// \brief Pull a value from the load-image given a specific address
    ///
    /// A contiguous chunk of memory is pulled from the load-image and returned as a
    /// constant value, respecting the endianness of the address space. The default implementation
    /// of this method pulls the value directly from the LoadImage object.
    /// \param spc is the address space to pull the value from
    /// \param offset is the starting address offset (from within the space) to pull the value from
    /// \param sz is the number of bytes to pull from memory
    /// \return indicated bytes arranged as a constant value
    virtual uintb getLoadImageValue(AddrSpace* spc, uintb offset, int4 sz) const;
    virtual void executeUnary(void);
    virtual void executeBinary(void);
    virtual void executeLoad(void);
    virtual void executeStore(void);
    //  virtual void executeBranch(void)=0;
    virtual bool executeCbranch(void);
    //  virtual void executeBranchind(void)=0;
    //  virtual void executeCall(void)=0;
    //  virtual void executeCallind(void)=0;
    //  virtual void executeCallother(void)=0;
    virtual void executeMultiequal(void);
    virtual void executeIndirect(void);
    virtual void executeSegmentOp(void);
    virtual void executeCpoolRef(void);
    virtual void executeNew(void);
    //  virtual void fallthruOp(void)=0;
public:
    EmulatePcodeOp(Architecture* g); ///< Constructor

    /// \brief Establish the current PcodeOp being emulated
    ///
    /// \param op is the PcodeOp that will next be executed via executeCurrentOp()
    void setCurrentOp(PcodeOp* op) {
        currentOp = op;
        currentBehave = op->getOpcode()->getBehavior();
    }
    virtual Address getExecuteAddress(void) const {
        return currentOp->getAddr();
    }

    /// \brief Given a specific Varnode, set the given value for it in the current machine state
    ///
    /// This is the placeholder internal operation for setting a Varnode value during emulation.
    /// The value is \e stored using the Varnode as the \e address and \e storage \e size.
    /// \param vn is the specific Varnode
    /// \param val is the constant value to store
    virtual void setVarnodeValue(Varnode* vn, uintb val) = 0;

    /// \brief Given a specific Varnode, retrieve the current value for it from the machine state
    ///
    /// This is the placeholder internal operation for obtaining a Varnode value during emulation.
    /// The value is \e loaded using the Varnode as the \e address and \e storage \e size.
    /// \param vn is the specific Varnode
    /// \return the corresponding value from the machine state
    virtual uintb getVarnodeValue(Varnode* vn) const = 0;
};

/// \brief Emulate a \e snippet of PcodeOps out of a functional context
///
/// Emulation is performed on a short sequence (\b snippet) of PcodeOpRaw objects.
/// Control-flow emulation is limited to this snippet; BRANCH and CBRANCH operations
/// can happen using p-code relative branching.  Executing BRANCHIND, CALL, CALLIND,
/// CALLOTHER, STORE, MULTIEQUAL, INDIRECT, SEGMENTOP, CPOOLOP, and NEW
/// ops is treated as illegal and an exception is thrown.
/// Expressions can only use temporary registers or read from the LoadImage.
///
/// The set of PcodeOpRaw objects in the snippet is provided by emitting p-code to the object
/// returned by buildEmitter().  This is designed for one-time initialization of this
/// class, which can be repeatedly used by calling resetMemory() between executions.
class EmulateSnippet : public Emulate {
    Architecture* glb;            ///< The underlying Architecture for the program being emulated
    vector<PcodeOpRaw*> opList;   ///< Sequence of p-code ops to be executed
    vector<VarnodeData*> varList; ///< Varnodes allocated for ops
    map<uintb, uintb> tempValues; ///< Values stored in temporary registers
    PcodeOpRaw* currentOp;        ///< Current p-code op being executed
    int4 pos;                     ///< Index of current p-code op being executed

    /// \brief Pull a value from the load-image given a specific address
    ///
    /// A contiguous chunk of memory is pulled from the load-image and returned as a
    /// constant value, respecting the endianness of the address space.
    /// \param spc is the address space to pull the value from
    /// \param offset is the starting address offset (from within the space) to pull the value from
    /// \param sz is the number of bytes to pull from memory
    /// \return indicated bytes arranged as a constant value
    uintb getLoadImageValue(AddrSpace* spc, uintb offset, int4 sz) const;
    virtual void executeUnary(void);
    virtual void executeBinary(void);
    virtual void executeLoad(void);
    virtual void executeStore(void);
    virtual void executeBranch(void);
    virtual bool executeCbranch(void);
    virtual void executeBranchind(void);
    virtual void executeCall(void);
    virtual void executeCallind(void);
    virtual void executeCallother(void);
    virtual void executeMultiequal(void);
    virtual void executeIndirect(void);
    virtual void executeSegmentOp(void);
    virtual void executeCpoolRef(void);
    virtual void executeNew(void);
    virtual void fallthruOp(void);

public:
    EmulateSnippet(Architecture* g) {
        glb = g;
        pos = 0;
        currentOp = (PcodeOpRaw*)0;
    } ///< Constructor
    virtual ~EmulateSnippet(void); ///< Destructor
    virtual void setExecuteAddress(const Address& addr) {
        setCurrentOp(0);
    }
    virtual Address getExecuteAddress(void) const {
        return currentOp->getAddr();
    }
    Architecture* getArch(void) const {
        return glb;
    } ///< Get the underlying Architecture

    /// \brief Reset the emulation snippet
    ///
    /// Reset the memory state, and set the first p-code op as current.
    void resetMemory(void) {
        tempValues.clear();
        setCurrentOp(0);
        emu_halted = false;
    }

    PcodeEmit* buildEmitter(const vector<OpBehavior*>& inst, uintb uniqReserve);
    bool checkForLegalCode(void) const;

    /// \brief Set the current executing p-code op by index
    ///
    /// The i-th p-code op in the snippet sequence is set as the currently executing op.
    /// \param i is the index
    void setCurrentOp(int4 i) {
        pos = i;
        currentOp = opList[i];
        currentBehave = currentOp->getBehavior();
    }

    /// \brief Set a temporary register value in the machine state
    ///
    /// The temporary Varnode's storage offset is used as key into the machine state map.
    /// \param offset is the temporary storage offset
    /// \param val is the value to put into the machine state
    void setVarnodeValue(uintb offset, uintb val) {
        tempValues[offset] = val;
    }
    uintb getVarnodeValue(VarnodeData* vn) const;
    uintb getTempValue(uintb offset) const;
};

#endif

// Converted declaration source: rangeutil_interface.cppm
#ifndef __RANGEUTIL_HH__
#define __RANGEUTIL_HH__

/// \brief A class for manipulating integer value ranges.
///
/// The idea is to have a representation of common sets of
/// values that a varnode might take on in analysis so that
/// the representation can be manipulated symbolically to
/// some extent.  The representation is a circular range
/// (determined by a half-open interval [left,right)), over
/// the integers mod 2^n,  where mask = 2^n-1.
/// The range can support a step, if some of the
/// least significant bits of the mask are set to zero.
///
/// The class then can
///   - Generate ranges based on a pcode condition:
///      -    x < 2      =>   left=0  right=2  mask=sizeof(x)
///      -    5 >= x     =>   left=5  right=0  mask=sizeof(x)
///
///   - Intersect and union ranges, if the result is another range
///   - Pull-back a range through a transformation operation
///   - Iterate
///
///   \code
///     val = range.getMin();
///     do {
///     } while(range.getNext(val));
///   \endcode
class CircleRange {
    uintb left;                  ///< Left boundary of the open range [left,right)
    uintb right;                 ///< Right boundary of the open range [left,right)
    uintb mask;                  ///< Bit mask defining the size (modulus) and stop of the range
    bool isempty;                ///< \b true if set is empty
    int4 step;                   ///< Explicit step size
    static const char arrange[]; ///< Map from raw overlaps to normalized overlap code
    void normalize(void);        ///< Normalize the representation of full sets
    void complement(void);       ///< Set \b this to the complement of itself
    bool convertToBoolean(void); ///< Convert \b this to boolean.
    static bool newStride(uintb mask, int4 step, int4 oldStep, uint4 rem, uintb& myleft, uintb& myright);
    static bool newDomain(uintb newMask, int4 newStep, uintb& myleft, uintb& myright);
    static char encodeRangeOverlaps(uintb op1left, uintb op1right, uintb op2left,
                                    uintb op2right); ///< Calculate overlap code
public:
    CircleRange(void) {
        isempty = true;
    } ///< Construct an empty range
    CircleRange(uintb lft, uintb rgt, int4 size, int4 stp);    ///< Construct given specific boundaries.
    CircleRange(bool val);                                     ///< Construct a boolean range
    CircleRange(uintb val, int4 size);                         ///< Construct range with single value
    void setRange(uintb lft, uintb rgt, int4 size, int4 step); ///< Set directly to a specific range
    void setRange(uintb val, int4 size);                       ///< Set range with a single value
    void setFull(int4 size);                                   ///< Set a completely full range
    bool isEmpty(void) const {
        return isempty;
    } ///< Return \b true if \b this range is empty
    bool isFull(void) const {
        return ((!isempty) && (step == 1) && (left == right));
    } ///< Return \b true if \b this contains all possible values
    bool isSingle(void) const {
        return (!isempty) && (right == ((left + step) & mask));
    } ///< Return \b true if \b this contains single value
    uintb getMin(void) const {
        return left;
    } ///< Get the left boundary of the range
    uintb getMax(void) const {
        return (right - step) & mask;
    } ///< Get the right-most integer contained in the range
    uintb getEnd(void) const {
        return right;
    } ///< Get the right boundary of the range
    uintb getMask(void) const {
        return mask;
    } ///< Get the mask
    uintb getSize(void) const; ///< Get the size of this range
    int4 getStep(void) const {
        return step;
    } ///< Get the step for \b this range
    int4 getMaxInfo(void) const;                   ///< Get maximum information content of range
    bool operator==(const CircleRange& op2) const; ///< Equals operator
    bool getNext(uintb& val) const {
        val = (val + step) & mask;
        return (val != right);
    } ///< Advance an integer within the range
    bool contains(const CircleRange& op2) const; ///< Check containment of another range in \b this.
    bool contains(uintb val) const;              ///< Check containment of a specific integer.
    int4 intersect(const CircleRange& op2);      ///< Intersect \b this with another range
    bool setNZMask(uintb nzmask, int4 size);     ///< Set the range based on a putative mask.
    int4 circleUnion(const CircleRange& op2);    ///< Union two ranges.
    bool minimalContainer(const CircleRange& op2,
                          int4 maxStep);     ///< Construct minimal range that contains both \b this and another range
    int4 invert(void);                       ///< Convert to complementary range
    void setStride(int4 newStep, uintb rem); ///< Set a new step on \b this range.
    bool pullBackUnary(OpCode opc, int4 inSize,
                       int4 outSize); ///< Pull-back \b this through the given unary operator
    bool pullBackBinary(OpCode opc, uintb val, int4 slot, int4 inSize,
                        int4 outSize); ///< Pull-back \b this thru binary operator
    Varnode* pullBack(PcodeOp* op, Varnode** constMarkup,
                      bool usenzmask); ///< Pull-back \b this range through given PcodeOp.
    bool pushForwardUnary(OpCode opc, const CircleRange& in1, int4 inSize,
                          int4 outSize); ///< Push-forward thru given unary operator
    bool pushForwardBinary(OpCode opc, const CircleRange& in1, const CircleRange& in2, int4 inSize, int4 outSize,
                           int4 maxStep);
    bool pushForwardTrinary(OpCode opc, const CircleRange& in1, const CircleRange& in2, const CircleRange& in3,
                            int4 inSize, int4 outSize, int4 maxStep);
    void widen(const CircleRange& op2, bool leftIsStable);       ///< Widen the unstable bound to match containing range
    int4 translate2Op(OpCode& opc, uintb& c, int4& cslot) const; ///< Translate range to a comparison op
    void printRaw(ostream& s) const;                             ///< Write a text representation of \b this to stream
};

class Partition; // Forward declaration
class Widener;   // Forward declaration

/// \brief A range of values attached to a Varnode within a data-flow subsystem
///
/// This class acts as both the set of values for the Varnode and as a node in a
/// sub-graph overlaying the full data-flow of the function containing the Varnode.
/// The values are stored in the CircleRange field and can be interpreted either as
/// absolute values (if \b typeCode is 0) or as values relative to a stack pointer
/// or some other register (if \b typeCode is non-zero).
class ValueSet {
public:
    static const int4 MAX_STEP; ///< Maximum step inferred for a value set
    /// \brief An external that can be applied to a ValueSet
    ///
    /// An Equation is attached to a particular ValueSet and its underlying Varnode
    /// providing additional restriction on the ValueSet of an input parameter of the
    /// operation producing the Varnode.
    class Equation {
        friend class ValueSet;
        int4 slot;         ///< The input parameter slot to which the constraint is attached
        int4 typeCode;     ///< The constraint characteristic 0=absolute 1=relative to a spacebase register
        CircleRange range; ///< The range constraint
    public:
        Equation(int4 s, int4 tc, const CircleRange& rng) {
            slot = s;
            typeCode = tc;
            range = rng;
        } ///< Constructor
    };

private:
    friend class ValueSetSolver;
    int4 typeCode;              ///< 0=pure constant 1=stack relative
    int4 numParams;             ///< Number of input parameters to defining operation
    int4 count;                 ///< Depth first numbering / widening count
    OpCode opCode;              ///< Op-code defining Varnode
    bool leftIsStable;          ///< Set to \b true if left boundary of range didn't change (last iteration)
    bool rightIsStable;         ///< Set to \b true if right boundary of range didn't change (last iteration)
    Varnode* vn;                ///< Varnode whose set this represents
    CircleRange range;          ///< Range of values or offsets in this set
    vector<Equation> equations; ///< Any equations associated with this value set
    Partition* partHead;        ///< If Varnode is a component head, pointer to corresponding Partition
    ValueSet* next;             ///< Next ValueSet to iterate
    bool doesEquationApply(int4 num,
                           int4 slot) const; ///< Does the indicated equation apply for the given input slot
    void setFull(void) {
        range.setFull(vn->getSize());
        typeCode = 0;
    } ///< Mark value set as possibly containing any value
    void setVarnode(Varnode* v, int4 tCode); ///< Attach \b this to given Varnode and set initial values
    void addEquation(int4 slot, int4 type,
                     const CircleRange& constraint); ///< Insert an equation restricting \b this value set
    void addLandmark(int4 type, const CircleRange& constraint) {
        addEquation(numParams, type, constraint);
    } ///< Add a widening landmark
    bool computeTypeCode(void);     ///< Figure out if \b this value set is absolute or relative
    bool iterate(Widener& widener); ///< Regenerate \b this value set from operator inputs
public:
    int4 getCount(void) const {
        return count;
    } ///< Get the current iteration count
    const CircleRange* getLandMark(void) const; ///< Get any \e landmark range
    int4 getTypeCode(void) const {
        return typeCode;
    } ///< Return '0' for normal constant, '1' for spacebase relative
    Varnode* getVarnode(void) const {
        return vn;
    } ///< Get the Varnode attached to \b this ValueSet
    const CircleRange& getRange(void) const {
        return range;
    } ///< Get the actual range of values
    bool isLeftStable(void) const {
        return leftIsStable;
    } ///< Return \b true if the left boundary hasn't been changing
    bool isRightStable(void) const {
        return rightIsStable;
    } ///< Return \b true if the right boundary hasn't been changing
    void printRaw(ostream& s) const; ///< Write a text description of \b to the given stream
};

/// \brief A range of nodes (within the weak topological ordering) that are iterated together
class Partition {
    friend class ValueSetSolver;
    ValueSet* startNode; ///< Starting node of component
    ValueSet* stopNode;  ///< Ending node of component
    bool isDirty;        ///< Set to \b true if a node in \b this component has changed this iteration
public:
    Partition(void) {
        startNode = (ValueSet*)0;
        stopNode = (ValueSet*)0;
        isDirty = false;
    } ///< Construct empty partition
};

/// \brief A special form of ValueSet associated with the \e read \e point of a Varnode
///
/// When a Varnode is read, it may have a more restricted range at the point of the read
/// compared to the full scope. This class officially stores the value set at the point
/// of the read (specified by PcodeOp and slot).  It is computed as a final step after
/// the main iteration has completed.
class ValueSetRead {
    friend class ValueSetSolver;
    int4 typeCode;                         ///< 0=pure constant 1=stack relative
    int4 slot;                             ///< The slot being read
    PcodeOp* op;                           ///< The PcodeOp at the point of the value set read
    CircleRange range;                     ///< Range of values or offsets in this set
    CircleRange equationConstraint;        ///< Constraint associated with the equation
    int4 equationTypeCode;                 ///< Type code of the associated equation
    bool leftIsStable;                     ///< Set to \b true if left boundary of range didn't change (last iteration)
    bool rightIsStable;                    ///< Set to \b true if right boundary of range didn't change (last iteration)
    void setPcodeOp(PcodeOp* o, int4 slt); ///< Establish \e read this value set corresponds to
    void addEquation(int4 slt, int4 type,
                     const CircleRange& constraint); ///< Insert an equation restricting \b this value set
public:
    int4 getTypeCode(void) const {
        return typeCode;
    } ///< Return '0' for normal constant, '1' for spacebase relative
    const CircleRange& getRange(void) const {
        return range;
    } ///< Get the actual range of values
    bool isLeftStable(void) const {
        return leftIsStable;
    } ///< Return \b true if the left boundary hasn't been changing
    bool isRightStable(void) const {
        return rightIsStable;
    } ///< Return \b true if the right boundary hasn't been changing
    void compute(void);              ///< Compute \b this value set
    void printRaw(ostream& s) const; ///< Write a text description of \b to the given stream
};

/// \brief Class holding a particular widening strategy for the ValueSetSolver iteration algorithm
///
/// This obects gets to decide when a value set gets \e frozen (checkFreeze()), meaning the set
/// doesn't change for the remaining iteration steps. It also gets to decide when and by how much
/// value sets get artificially increased in size to accelerate reaching their stable state (doWidening()).
class Widener {
public:
    virtual ~Widener(void) {} ///< Destructor

    /// \brief Upon entering a fresh partition, determine how the given ValueSet count should be reset
    ///
    /// \param valueSet is the given value set
    /// \return the value of the iteration counter to reset to
    virtual int4 determineIterationReset(const ValueSet& valueSet) = 0;

    /// \brief Check if the given value set has been frozen for the remainder of the iteration process
    ///
    /// \param valueSet is the given value set
    /// \return \b true if the valueSet will no longer change
    virtual bool checkFreeze(const ValueSet& valueSet) = 0;

    /// \brief For an iteration that isn't stabilizing attempt to widen the given ValueSet
    ///
    /// Change the given range based on its previous iteration so that it stabilizes more
    /// rapidly on future iterations.
    /// \param valueSet is the given value set
    /// \param range is the previous form of the given range (and storage for the widening result)
    /// \param newRange is the current iteration of the given range
    /// \return \b true if widening succeeded
    virtual bool doWidening(const ValueSet& valueSet, CircleRange& range, const CircleRange& newRange) = 0;
};

/// \brief Class for doing normal widening
///
/// Widening is attempted at a specific iteration. If a landmark is available, it is used
/// to do a controlled widening, holding the stable range boundary constant. Otherwise a
/// full range is produced.  At a later iteration, a full range is produced automatically.
class WidenerFull : public Widener {
    int4 widenIteration; ///< The iteration at which widening is attempted
    int4 fullIteration;  ///< The iteration at which a full range is produced
public:
    WidenerFull(void) {
        widenIteration = 2;
        fullIteration = 5;
    } ///< Constructor with default iterations
    WidenerFull(int4 wide, int4 full) {
        widenIteration = wide;
        fullIteration = full;
    } ///< Constructor specifying iterations
    virtual int4 determineIterationReset(const ValueSet& valueSet);
    virtual bool checkFreeze(const ValueSet& valueSet);
    virtual bool doWidening(const ValueSet& valueSet, CircleRange& range, const CircleRange& newRange);
};

/// \brief Class for freezing value sets at a specific iteration (to accelerate convergence)
///
/// The value sets don't reach a true stable state but instead lock in a description of the
/// first few values that \e reach a given Varnode. The ValueSetSolver does normal iteration,
/// but individual ValueSets \e freeze after a specific number of iterations (3 by default),
/// instead of growing to a true stable state. This gives evidence of iteration in the underlying
/// code, showing the initial value and frequently the step size.
class WidenerNone : public Widener {
    int4 freezeIteration; ///< The iteration at which all change ceases
public:
    WidenerNone(void) {
        freezeIteration = 3;
    }
    virtual int4 determineIterationReset(const ValueSet& valueSet);
    virtual bool checkFreeze(const ValueSet& valueSet);
    virtual bool doWidening(const ValueSet& valueSet, CircleRange& range, const CircleRange& newRange);
};

/// \brief Class that determines a ValueSet for each Varnode in a data-flow system
///
/// This class uses \e value \e set \e analysis to calculate (an overestimation of)
/// the range of values that can reach each Varnode.  The system is formed by providing
/// a set of Varnodes for which the range is desired (the sinks) via establishValueSets().
/// This creates a system of Varnodes (within the single function) that can flow to the sinks.
/// Running the method solve() does the analysis, and the caller can examine the results
/// by examining the ValueSet attached to any of the Varnodes in the system (via Varnode::getValueSet()).
/// The ValueSetSolver::solve() starts with minimal value sets and does iteration steps by pushing
/// them through the PcodeOps until stability is reached. A Widener object is passed to solve()
/// which selects the specific strategy for accelerating convergence.
class ValueSetSolver {
    /// \brief An iterator over out-bound edges for a single ValueSet node in a data-flow system
    ///
    /// This is a helper class for walking a collection of ValueSets as a graph.
    /// Mostly the graph mirrors the data-flow of the Varnodes underlying the ValueSets, but
    /// there is support for a simulated root node. This class acts as an iterator over the outgoing
    /// edges of a particular ValueSet in the graph.
    class ValueSetEdge {
        const vector<ValueSet*>* rootEdges;  ///< The list of nodes attached to the simulated root node (or NULL)
        int4 rootPos;                        ///< The iterator position for the simulated root node
        Varnode* vn;                         ///< The Varnode attached to a normal ValueSet node (or NULL)
        list<PcodeOp*>::const_iterator iter; ///< The iterator position for a normal ValueSet node
    public:
        ValueSetEdge(ValueSet* node, const vector<ValueSet*>& roots);
        ValueSet* getNext(void);
    };

    list<ValueSet> valueNodes;                 ///< Storage for all the current value sets
    map<SeqNum, ValueSetRead> readNodes;       ///< Additional, after iteration, add-on value sets
    Partition orderPartition;                  ///< Value sets in iteration order
    list<Partition> recordStorage;             ///< Storage for the Partitions establishing components
    vector<ValueSet*> rootNodes;               ///< Values treated as inputs
    vector<ValueSet*> nodeStack;               ///< Stack used to generate the topological ordering
    int4 depthFirstIndex;                      ///< (Global) depth first numbering for topological ordering
    int4 numIterations;                        ///< Count of individual ValueSet iterations
    int4 maxIterations;                        ///< Maximum number of iterations before forcing termination
    void newValueSet(Varnode* vn, int4 tCode); ///< Allocate storage for a new ValueSet
    static void partitionPrepend(ValueSet* vertex, Partition& part); ///< Prepend a vertex to a partition
    static void partitionPrepend(const Partition& head,
                                 Partition& part);     ///< Prepend full Partition to given Partition
    void partitionSurround(Partition& part);           ///< Create a full partition component
    void component(ValueSet* vertex, Partition& part); ///< Generate a partition component given its head
    int4 visit(ValueSet* vertex, Partition& part);     ///< Recursively walk the data-flow graph finding partitions
    void establishTopologicalOrder(void);              ///< Find the optimal order for iterating through the ValueSets
    void generateTrueEquation(Varnode* vn, PcodeOp* op, int4 slot, int4 type, const CircleRange& range);
    void generateFalseEquation(Varnode* vn, PcodeOp* op, int4 slot, int4 type, const CircleRange& range);
    void applyConstraints(Varnode* vn, int4 type, const CircleRange& range, PcodeOp* cbranch);
    void constraintsFromPath(int4 type, CircleRange& lift, Varnode* startVn, Varnode* endVn, PcodeOp* cbranch);
    void constraintsFromCBranch(PcodeOp* cbranch); ///< Generate constraints arising from the given branch
    void generateConstraints(const vector<Varnode*>& worklist,
                             const vector<PcodeOp*>& reads); ///< Generate constraints given a system of Varnodes
    bool checkRelativeConstant(Varnode* vn, int4& typeCode,
                               uintb& value) const; ///< Check if the given Varnode is a \e relative constant
    void generateRelativeConstraint(PcodeOp* compOp, PcodeOp* cbranch); ///< Try to find a \e relative constraint
public:
    void establishValueSets(const vector<Varnode*>& sinks, const vector<PcodeOp*>& reads, Varnode* stackReg,
                            bool indirectAsCopy);
    int4 getNumIterations(void) const {
        return numIterations;
    } ///< Get the current number of iterations
    void solve(int4 max, Widener& widener); ///< Iterate the ValueSet system until it stabilizes
    list<ValueSet>::const_iterator beginValueSets(void) const {
        return valueNodes.begin();
    } ///< Start of all ValueSets in the system
    list<ValueSet>::const_iterator endValueSets(void) const {
        return valueNodes.end();
    } ///< End of all ValueSets in the system
    map<SeqNum, ValueSetRead>::const_iterator beginValueSetReads(void) const {
        return readNodes.begin();
    } ///< Start of ValueSetReads
    map<SeqNum, ValueSetRead>::const_iterator endValueSetReads(void) const {
        return readNodes.end();
    } ///< End of ValueSetReads
    const ValueSetRead& getValueSetRead(const SeqNum& seq) {
        return (*readNodes.find(seq)).second;
    } ///< Get ValueSetRead by SeqNum
#ifdef CPUI_DEBUG
    void dumpValueSets(ostream& s) const;
#endif
};

/// \param op2 is the range to compare \b this to
/// \return \b true if the two ranges are equal
inline bool CircleRange::operator==(const CircleRange& op2) const

{
    if (isempty != op2.isempty)
        return false;
    if (isempty)
        return true;
    return (left == op2.left) && (right == op2.right) && (mask == op2.mask) && (step == op2.step);
}

/// If two ranges are labeled [l , r) and  [op2.l, op2.r), the
/// overlap of the ranges can be characterized by listing the four boundary
/// values  in order, as the circle is traversed in a clock-wise direction.  This characterization can be
/// further normalized by starting the list at op2.l, unless op2.l is contained in the range [l, r).
/// In which case, the list should start with l.  You get the following 6 categories
///    - a  = (l r op2.l op2.r)
///    - b  = (l op2.l r op2.r)
///    - c  = (l op2.l op2.r r)
///    - d  = (op2.l l r op2.r)
///    - e  = (op2.l l op2.r r)
///    - f  = (op2.l op2.r l r)
///    - g  = (l op2.r op2.l r)
///
/// Given 2 ranges, this method calculates the category code for the overlap.
/// \param op1left is left boundary of the first range
/// \param op1right is the right boundary of the first range
/// \param op2left is the left boundary of the second range
/// \param op2right is the right boundary of the second range
/// \return the character code of the normalized overlap category
inline char CircleRange::encodeRangeOverlaps(uintb op1left, uintb op1right, uintb op2left, uintb op2right)

{
    int4 val = (op1left <= op1right) ? 0x20 : 0;
    val |= (op1left <= op2left) ? 0x10 : 0;
    val |= (op1left <= op2right) ? 0x8 : 0;
    val |= (op1right <= op2left) ? 4 : 0;
    val |= (op1right <= op2right) ? 2 : 0;
    val |= (op2left <= op2right) ? 1 : 0;
    return arrange[val];
}

/// Perform basic checks that the selected Equation exists and applies
/// to the indicated input slot.
/// \param num is the index selecting an Equation
/// \param slot is the indicated slot
/// \return \b true if the Equation exists and applies
inline bool ValueSet::doesEquationApply(int4 num, int4 slot) const

{
    if (num < equations.size()) {
        if (equations[num].slot == slot) {
            if (equations[num].typeCode == typeCode)
                return true;
        }
    }
    return false;
}

/// \param vertex is the node that will be prepended
/// \param part is the Partition being modified
inline void ValueSetSolver::partitionPrepend(ValueSet* vertex, Partition& part)

{
    vertex->next = part.startNode; // Attach new vertex to beginning of list
    part.startNode = vertex;       // Change the first value set to be the new vertex
    if (part.stopNode == (ValueSet*)0)
        part.stopNode = vertex;
}

/// \param head is the partition to be prepended
/// \param part is the given partition being modified (prepended to)
inline void ValueSetSolver::partitionPrepend(const Partition& head, Partition& part)

{
    head.stopNode->next = part.startNode;
    part.startNode = head.startNode;
    if (part.stopNode == (ValueSet*)0)
        part.stopNode = head.stopNode;
}

#endif

// Converted declaration source: jumptable_interface.cppm
#ifndef __JUMPTABLE_HH__
#define __JUMPTABLE_HH__

class EmulateFunction;

extern AttributeId ATTRIB_LABEL; ///< Marshaling attribute "label"
extern AttributeId ATTRIB_NUM;   ///< Marshaling attribute "num"

extern ElementId ELEM_BASICOVERRIDE; ///< Marshaling element \<basicoverride>
extern ElementId ELEM_DEST;          ///< Marshaling element \<dest>
extern ElementId ELEM_JUMPTABLE;     ///< Marshaling element \<jumptable>
extern ElementId ELEM_LOADTABLE;     ///< Marshaling element \<loadtable>
extern ElementId ELEM_NORMADDR;      ///< Marshaling element \<normaddr>
extern ElementId ELEM_NORMHASH;      ///< Marshaling element \<normhash>
extern ElementId ELEM_STARTVAL;      ///< Marshaling element \<startval>

/// \brief Exception thrown for a thunk mechanism that looks like a jump-table
struct JumptableThunkError : public LowlevelError {
    JumptableThunkError(const string& s) : LowlevelError(s) {} ///< Construct with an explanatory string
};

/// \brief A description where and how data was loaded from memory
///
/// This is a generic table description, giving the starting address
/// of the table, the size of an entry, and number of entries.
class LoadTable {
    friend class EmulateFunction;
    Address addr; ///< Starting address of table
    int4 size;    ///< Size of table entry
    int4 num;     ///< Number of entries in table;
public:
    LoadTable(void) {} // Constructor for use with decode
    LoadTable(const Address& ad, int4 sz) {
        addr = ad, size = sz;
        num = 1;
    } ///< Constructor for a single entry table
    LoadTable(const Address& ad, int4 sz, int4 nm) {
        addr = ad;
        size = sz;
        num = nm;
    } ///< Construct a full table
    bool operator<(const LoadTable& op2) const {
        return (addr < op2.addr);
    } ///< Compare \b this with another table by address
    void encode(Encoder& encoder) const;                 ///< Encode a description of \b this as an \<loadtable> element
    void decode(Decoder& decoder);                       ///< Decode \b this table from a \<loadtable> element
    static void collapseTable(vector<LoadTable>& table); ///< Collapse a sequence of table descriptions
};

/// \brief All paths from a (putative) switch variable to the CPUI_BRANCHIND
///
/// This is a container for intersecting paths during the construction of a
/// JumpModel.  It contains every PcodeOp from some starting Varnode through
/// all paths to a specific BRANCHIND.  The paths can split and rejoin. This also
/// keeps track of Varnodes that are present on \e all paths, as these are the
/// potential switch variables for the model.
class PathMeld {

    /// \brief A PcodeOp in the path set associated with the last Varnode in the intersection
    ///
    /// This links a PcodeOp to the point where the flow path to it split from common path
    struct RootedOp {
        PcodeOp* op; ///< An op in the container
        int4 rootVn; ///< The index, within commonVn, of the Varnode at the split point
        RootedOp(PcodeOp* o, int4 root) {
            op = o;
            rootVn = root;
        } ///< Constructor
    };
    vector<Varnode*> commonVn; ///< Varnodes in common with all paths
    vector<RootedOp> opMeld;   ///< All the ops for the melded paths
    void internalIntersect(vector<int4>& parentMap);
    int4 meldOps(const vector<PcodeOpNode>& path, int4 cutOff, const vector<int4>& parentMap);
    void truncatePaths(int4 cutPoint);

public:
    void set(const PathMeld& op2);               ///< Copy paths from another container
    void set(const vector<PcodeOpNode>& path);   ///< Initialize \b this to be a single path
    void set(PcodeOp* op, Varnode* vn);          ///< Initialize \b this container to a single node "path"
    void append(const PathMeld& op2);            ///< Append a new set of paths to \b this set of paths
    void clear(void);                            ///< Clear \b this to be an empty container
    void meld(vector<PcodeOpNode>& path);        ///< Meld a new path into \b this container
    void markPaths(bool val, int4 startVarnode); ///< Mark PcodeOps paths from the given start
    int4 numCommonVarnode(void) const {
        return commonVn.size();
    } ///< Return the number of Varnodes common to all paths
    int4 numOps(void) const {
        return opMeld.size();
    } ///< Return the number of PcodeOps across all paths
    Varnode* getVarnode(int4 i) const {
        return commonVn[i];
    } ///< Get the i-th common Varnode
    Varnode* getOpParent(int4 i) const {
        return commonVn[opMeld[i].rootVn];
    } ///< Get the split-point for the i-th PcodeOp
    PcodeOp* getOp(int4 i) const {
        return opMeld[i].op;
    } ///< Get the i-th PcodeOp
    PcodeOp* getEarliestOp(int4 pos) const; ///< Find \e earliest PcodeOp that has a specific common Varnode as input
    bool isLoadInPath(int4 i) const;        ///< Return \b true if a LOAD exists in the common path
    bool empty(void) const {
        return commonVn.empty();
    } ///< Return \b true if \b this container holds no paths
};

/// \brief A light-weight emulator to calculate switch targets from switch variables
///
/// We assume we only have to store memory state for individual Varnodes and that dynamic
/// LOADs are resolved from the LoadImage. BRANCH and CBRANCH emulation will fail, there can
/// only be one execution path, although there can be multiple data-flow paths.
class EmulateFunction : public EmulatePcodeOp {
    Funcdata* fd;                    ///< The function being emulated
    map<Varnode*, uintb> varnodeMap; ///< Light-weight memory state based on Varnodes
    vector<LoadTable>* loadpoints;   ///< The set of collected LOAD records (if non-null)
    virtual void executeLoad(void);
    virtual void executeBranch(void);
    virtual void executeBranchind(void);
    virtual void executeCall(void);
    virtual void executeCallind(void);
    virtual void executeCallother(void);
    virtual void fallthruOp(void);

public:
    EmulateFunction(Funcdata* f); ///< Constructor
    void setLoadCollect(vector<LoadTable>* val) {
        loadpoints = val;
    } ///< Set where/if we collect LOAD information
    virtual void setExecuteAddress(const Address& addr);
    virtual uintb getVarnodeValue(Varnode* vn) const;
    virtual void setVarnodeValue(Varnode* vn, uintb val);
    uintb emulatePath(uintb val, const PathMeld& pathMeld, PcodeOp* startop, Varnode* startvn);
};

class FlowInfo;
class JumpTable;

/// \brief A (putative) switch variable Varnode and a constraint imposed by a CBRANCH
///
/// The record constrains a specific Varnode.  If the associated CBRANCH is followed
/// along the path that reaches the switch's BRANCHIND, then we have an explicit
/// description of the possible values the Varnode can hold.
class GuardRecord {
    PcodeOp* cbranch;   ///< PcodeOp CBRANCH the branches around the switch
    PcodeOp* readOp;    ///< The immediate PcodeOp causing the restriction
    Varnode* vn;        ///< The Varnode being restricted
    Varnode* baseVn;    ///< Value being (quasi)copied to the Varnode
    int4 indpath;       ///< Specific CBRANCH path going to the switch
    int4 bitsPreserved; ///< Number of bits copied (all other bits are zero)
    CircleRange range;  ///< Range of values causing the CBRANCH to take the path to the switch
    bool unrolled;      ///< \b true if guarding CBRANCH is duplicated across multiple blocks
public:
    GuardRecord(PcodeOp* bOp, PcodeOp* rOp, int4 path, const CircleRange& rng, Varnode* v,
                bool unr = false); ///< Constructor
    bool isUnrolled(void) const {
        return unrolled;
    } ///< Is \b this guard duplicated across multiple blocks
    PcodeOp* getBranch(void) const {
        return cbranch;
    } ///< Get the CBRANCH associated with \b this guard
    PcodeOp* getReadOp(void) const {
        return readOp;
    } ///< Get the PcodeOp immediately causing the restriction
    int4 getPath(void) const {
        return indpath;
    } ///< Get the specific path index going towards the switch
    const CircleRange& getRange(void) const {
        return range;
    } ///< Get the range of values causing the switch path to be taken
    void clear(void) {
        cbranch = (PcodeOp*)0;
    } ///< Mark \b this guard as unused
    int4 valueMatch(Varnode* vn2, Varnode* baseVn2, int4 bitsPreserved2) const;
    static int4 oneOffMatch(PcodeOp* op1, PcodeOp* op2);
    static Varnode* quasiCopy(Varnode* vn, int4& bitsPreserved);
};

/// \brief An iterator over values a switch variable can take
///
/// This iterator is intended to provide the start value for emulation
/// of a jump-table model to obtain the associated jump-table destination.
/// Each value can be associated with a starting Varnode and PcodeOp in
/// the function being emulated, via getStartVarnode() and getStartOp().
class JumpValues {
public:
    virtual ~JumpValues(void) {}
    virtual void truncate(int4 nm) = 0;         ///< Truncate the number of values to the given number
    virtual uintb getSize(void) const = 0;      ///< Return the number of values the variables can take
    virtual bool contains(uintb val) const = 0; ///< Return \b true if the given value is in the set of possible values

    /// \brief Initialize \b this for iterating over the set of possible values
    ///
    /// \return \b true if there are any values to iterate over
    virtual bool initializeForReading(void) const = 0;

    virtual bool next(void) const = 0;      ///< Advance the iterator, return \b true if there is another value
    virtual uintb getValue(void) const = 0; ///< Get the current value
    virtual Varnode* getStartVarnode(void) const = 0; ///< Get the Varnode associated with the current value
    virtual PcodeOp* getStartOp(void) const = 0;      ///< Get the PcodeOp associated with the current value
    virtual bool isReversible(void) const = 0; ///< Return \b true if the current value can be reversed to get a label
    virtual JumpValues* clone(void) const = 0; ///< Clone \b this iterator
    static const uint8 NO_LABEL;               ///< Jump-table label reserved to indicate \e no \e label
};

/// \brief single entry switch variable that can take a range of values
class JumpValuesRange : public JumpValues {
protected:
    CircleRange range;    ///< Acceptable range of values for the normalized switch variable
    Varnode* normqvn;     ///< Varnode representing the normalized switch variable
    PcodeOp* startop;     ///< First PcodeOp in the jump-table calculation
    mutable uintb curval; ///< The current value pointed to be the iterator
public:
    /// \brief Set the range of values explicitly
    void setRange(const CircleRange& rng, Varnode* vn, PcodeOp* op) {
        range = rng;
        normqvn = vn;
        startop = op;
    }
    const CircleRange& getRange(void) const {
        return range;
    } ///< Get the full range of values
    virtual void truncate(int4 nm);
    virtual uintb getSize(void) const;
    virtual bool contains(uintb val) const;
    virtual bool initializeForReading(void) const;
    virtual bool next(void) const;
    virtual uintb getValue(void) const;
    virtual Varnode* getStartVarnode(void) const;
    virtual PcodeOp* getStartOp(void) const;
    virtual bool isReversible(void) const {
        return true;
    }
    virtual JumpValues* clone(void) const;
};

/// \brief A jump-table starting range with two possible execution paths
///
/// This extends the basic JumpValuesRange having a single entry switch variable and
/// adds a second entry point that takes only a single value. This value comes last in the iteration.
class JumpValuesRangeDefault : public JumpValuesRange {
    uintb extravalue;       ///< The extra value
    Varnode* extravn;       ///< The starting Varnode associated with the extra value
    PcodeOp* extraop;       ///< The starting PcodeOp associated with the extra value
    mutable bool lastvalue; ///< \b true if the extra value has been visited by the iterator
public:
    void setExtraValue(uintb val) {
        extravalue = val;
    } ///< Set the extra value explicitly
    void setDefaultVn(Varnode* vn) {
        extravn = vn;
    } ///< Set the associated start Varnode
    void setDefaultOp(PcodeOp* op) {
        extraop = op;
    } ///< Set the associated start PcodeOp
    virtual uintb getSize(void) const;
    virtual bool contains(uintb val) const;
    virtual bool initializeForReading(void) const;
    virtual bool next(void) const;
    virtual Varnode* getStartVarnode(void) const;
    virtual PcodeOp* getStartOp(void) const;
    virtual bool isReversible(void) const {
        return !lastvalue;
    } // The -extravalue- is not reversible
    virtual JumpValues* clone(void) const;
};

/// \brief A jump-table execution model
///
/// This class holds details of the model and recovers these details in various stages.
/// The model concepts include:
///   - Address Table, the set of destination addresses the jump-table can produce.
///   - Normalized Switch Variable, the Varnode with the most restricted set of values used
///       by the model to produce the destination addresses.
///   - Unnormalized Switch Variable, the Varnode being switched on, as seen in the decompiler output.
///   - Case labels, switch variable values associated with specific destination addresses.
///   - Guards, CBRANCH ops that enforce the normalized switch variable's value range.
class JumpModel {
protected:
    JumpTable* jumptable; ///< The jump-table that is building \b this model
public:
    JumpModel(JumpTable* jt) {
        jumptable = jt;
    } ///< Construct given a parent jump-table
    virtual ~JumpModel(void) {}                ///< Destructor
    virtual bool isOverride(void) const = 0;   ///< Return \b true if \b this model was manually overridden
    virtual int4 getTableSize(void) const = 0; ///< Return the number of entries in the address table

    /// \brief Attempt to recover details of the model, given a specific BRANCHIND
    ///
    /// This generally recovers the normalized switch variable and any guards.
    /// \param fd is the function containing the switch
    /// \param indop is the given BRANCHIND
    /// \param previous (if not NULL) is a previous version of the model we are trying to match
    /// \param maxtablesize is maximum number of address table entries to allow in the model
    /// \return \b true if details of the model were successfully recovered
    virtual bool recoverModel(Funcdata* fd, PcodeOp* indop, const JumpModel* previous, uint4 maxtablesize) = 0;

    /// \brief Construct the explicit list of target addresses (the Address Table) from \b this model
    ///
    /// The addresses produced all come from the BRANCHIND and may not be deduped. Alternate guard
    /// destinations are not yet included.
    /// \param fd is the function containing the switch
    /// \param indop is the root BRANCHIND of the switch
    /// \param addresstable will hold the list of Addresses
    /// \param loadpoints if non-null will hold LOAD table information used by the model
    /// \param loadcounts if non-null will hold number of LOADs per switch value
    virtual void buildAddresses(Funcdata* fd, PcodeOp* indop, vector<Address>& addresstable,
                                vector<LoadTable>* loadpoints, vector<int4>* loadcounts) const = 0;

    /// \brief Recover the unnormalized switch variable
    ///
    /// The normalized switch variable must already be recovered. The amount of normalization between
    /// the two switch variables can be restricted.
    /// \param maxaddsub is a restriction on arithmetic operations
    /// \param maxleftright is a restriction on shift operations
    /// \param maxext is a restriction on extension operations
    virtual void findUnnormalized(uint4 maxaddsub, uint4 maxleftright, uint4 maxext) = 0;

    /// \brief Recover \e case labels associated with the Address table
    ///
    /// The unnormalized switch variable must already be recovered.  Values that the normalized
    /// switch value can hold or walked back to obtain the value that the unnormalized switch
    /// variable would hold. Labels are returned in the order provided by normalized switch
    /// variable iterator JumpValues.
    /// \param fd is the function containing the switch
    /// \param addresstable is the address table (used to label code blocks with bad or missing labels)
    /// \param label will hold recovered labels in JumpValues order
    /// \param orig is the JumpModel to use for the JumpValues iterator
    virtual void buildLabels(Funcdata* fd, vector<Address>& addresstable, vector<uintb>& label,
                             const JumpModel* orig) const = 0;

    /// \brief Do normalization of the given switch specific to \b this model.
    ///
    /// The PcodeOp machinery is removed so it looks like the CPUI_BRANCHIND simply takes the
    /// switch variable as an input Varnode and automatically interprets its values to reach
    /// the correct destination.
    /// \param fd is the function containing the switch
    /// \param indop is the given switch as a CPUI_BRANCHIND
    /// \return the Varnode holding the final unnormalized switch variable
    virtual Varnode* foldInNormalization(Funcdata* fd, PcodeOp* indop) = 0;

    /// \brief Eliminate any \e guard code involved in computing the switch destination
    ///
    /// We now think of the BRANCHIND as encompassing any guard function.
    /// \param fd is the function containing the switch
    /// \param jump is the JumpTable owning \b this model.
    virtual bool foldInGuards(Funcdata* fd, JumpTable* jump) = 0;

    /// \brief Perform a sanity check on recovered addresses
    ///
    /// Individual addresses are checked against the function or its program to determine
    /// if they are reasonable. This method can optionally remove addresses from the table.
    /// If it does so, the underlying model is changed to reflect the removal.
    /// Passing in \b loadcounts indicates that LOAD addresses were collected in \b loadpoints,
    /// which may need to have elements removed as well.
    /// \param fd is the function containing the switch
    /// \param indop is the root BRANCHIND of the switch
    /// \param addresstable is the list of recovered Addresses, which may be modified
    /// \param loadpoints are any LOAD addresses associated with the table
    /// \param loadcounts (if non-null) associates each switch value with the count of LOADs used
    /// \return \b true if there are (at least some) reasonable addresses in the table
    virtual bool sanityCheck(Funcdata* fd, PcodeOp* indop, vector<Address>& addresstable, vector<LoadTable>& loadpoints,
                             vector<int4>* loadcounts) = 0;

    virtual JumpModel* clone(JumpTable* jt) const = 0; ///< Clone \b this model

    /// \brief Clear any non-permanent aspects of the model
    virtual void clear(void) {}

    /// \brief Encode \b this model to a stream
    ///
    /// \param encoder is the stream encoder
    virtual void encode(Encoder& encoder) const {}

    /// \brief Decode \b this model from a stream
    ///
    /// \param decoder is the stream decoder
    virtual void decode(Decoder& decoder) {}
};

/// \brief A trivial jump-table model, where the BRANCHIND input Varnode is the switch variable
///
/// This class treats the input Varnode to the BRANCHIND as the switch variable, and recovers
/// its possible values from the existing block structure. This is used when the flow following
/// fork recovers destination addresses, but the switch normalization action is unable to recover
/// the model.
class JumpModelTrivial : public JumpModel {
    uint4 size; ///< Number of addresses in the table as reported by the JumpTable
public:
    JumpModelTrivial(JumpTable* jt) : JumpModel(jt) {
        size = 0;
    } ///< Construct given a parent JumpTable
    virtual bool isOverride(void) const {
        return false;
    }
    virtual int4 getTableSize(void) const {
        return size;
    }
    virtual bool recoverModel(Funcdata* fd, PcodeOp* indop, const JumpModel* previous, uint4 maxtablesize);
    virtual void buildAddresses(Funcdata* fd, PcodeOp* indop, vector<Address>& addresstable,
                                vector<LoadTable>* loadpoints, vector<int4>* loadcounts) const;
    virtual void findUnnormalized(uint4 maxaddsub, uint4 maxleftright, uint4 maxext) {}
    virtual void buildLabels(Funcdata* fd, vector<Address>& addresstable, vector<uintb>& label,
                             const JumpModel* orig) const;
    virtual Varnode* foldInNormalization(Funcdata* fd, PcodeOp* indop) {
        return (Varnode*)0;
    }
    virtual bool foldInGuards(Funcdata* fd, JumpTable* jump) {
        return false;
    }
    virtual bool sanityCheck(Funcdata* fd, PcodeOp* indop, vector<Address>& addresstable, vector<LoadTable>& loadpoints,
                             vector<int4>* loadcounts) {
        return true;
    }
    virtual JumpModel* clone(JumpTable* jt) const;
};

/// \brief The basic switch model
///
/// This is the most common model:
///   - A straight-line calculation from switch variable to BRANCHIND
///   - The switch variable is bounded by one or more \e guards that branch around the BRANCHIND
///   - The unnormalized switch variable is recovered from the normalized variable through some basic transforms
class JumpBasic : public JumpModel {
protected:
    JumpValuesRange* jrange;          ///< Range of values for the (normalized) switch variable
    PathMeld pathMeld;                ///< Set of PcodeOps and Varnodes producing the final target addresses
    vector<GuardRecord> selectguards; ///< Any guards associated with \b model
    int4 varnodeIndex;                ///< Position of the normalized switch Varnode within PathMeld
    Varnode* normalvn;                ///< Normalized switch Varnode
    Varnode* switchvn;                ///< Unnormalized switch Varnode
    static bool
    isprune(Varnode* vn); ///< Do we prune in here in our depth-first search for the normalized switch variable
    static bool ispoint(Varnode* vn);   ///< Is it possible for the given Varnode to be a switch variable?
    static int4 getStride(Varnode* vn); ///< Get the step/stride associated with the Varnode
    static uintb backup2Switch(Funcdata* fd, uintb output, Varnode* outvn, Varnode* invn);
    static bool
    duplicateVarnodes(const vector<Varnode*>& arr); ///< Return \b true if all array elements are the same Varnode
    void getInitialRange(Varnode* vn,
                         CircleRange& rng) const; ///< Get initial range of values the given Varnode can take
    void findDeterminingVarnodes(PcodeOp* op, int4 slot);
    void analyzeGuards(BlockBasic* bl, int4 pathout);
    void calcRange(Varnode* vn, CircleRange& rng) const;
    bool isPreferredRange(int4 pos, const CircleRange& newRange);
    void findSmallestNormal(const JumpBasic* previous);
    void findNormalized(Funcdata* fd, BlockBasic* rootbl, int4 pathout, const JumpModel* previous, uint4 maxtablesize);
    void markFoldableGuards();
    void markModel(bool val); ///< Mark (or unmark) all PcodeOps involved in the model
    bool flowsOnlyToModel(Varnode* vn,
                          PcodeOp* trailOp); ///< Check if the given Varnode flows to anything other than \b this model
    bool checkCommonCbranch(vector<Varnode*>& varArray,
                            BlockBasic* bl); ///< Check that all incoming blocks end with a CBRANCH
    void checkUnrolledGuard(BlockBasic* bl, int4 maxpullback, bool usenzmask);

    /// \brief Eliminate the given guard to \b this switch
    ///
    /// We \e disarm the guard instructions by making the guard condition
    /// always \b false.  If the simplification removes the unusable branches,
    /// we are left with only one path through the switch.
    /// \param fd is the function containing the switch
    /// \param guard is a description of the particular guard mechanism
    /// \param jump is the JumpTable owning \b this model
    /// \return \b true if a change was made to data-flow
    virtual bool foldInOneGuard(Funcdata* fd, GuardRecord& guard, JumpTable* jump);

public:
    JumpBasic(JumpTable* jt) : JumpModel(jt) {
        jrange = (JumpValuesRange*)0;
    } ///< Construct given a parent JumpTable
    const PathMeld& getPathMeld(void) const {
        return pathMeld;
    } ///< Get the possible of paths to the switch
    const JumpValuesRange* getValueRange(void) const {
        return jrange;
    } ///< Get the normalized value iterator
    virtual ~JumpBasic(void);
    virtual bool isOverride(void) const {
        return false;
    }
    virtual int4 getTableSize(void) const {
        return jrange->getSize();
    }
    virtual bool recoverModel(Funcdata* fd, PcodeOp* indop, const JumpModel* previous, uint4 maxtablesize);
    virtual void buildAddresses(Funcdata* fd, PcodeOp* indop, vector<Address>& addresstable,
                                vector<LoadTable>* loadpoints, vector<int4>* loadcounts) const;
    virtual void findUnnormalized(uint4 maxaddsub, uint4 maxleftright, uint4 maxext);
    virtual void buildLabels(Funcdata* fd, vector<Address>& addresstable, vector<uintb>& label,
                             const JumpModel* orig) const;
    virtual Varnode* foldInNormalization(Funcdata* fd, PcodeOp* indop);
    virtual bool foldInGuards(Funcdata* fd, JumpTable* jump);
    virtual bool sanityCheck(Funcdata* fd, PcodeOp* indop, vector<Address>& addresstable, vector<LoadTable>& loadpoints,
                             vector<int4>* loadcounts);
    virtual JumpModel* clone(JumpTable* jt) const;
    virtual void clear(void);
};

/// \brief A basic jump-table model with an added default address path
///
/// This model expects two paths to the switch, 1 from a default value, 1 from the other values that hit the switch
/// If A is the guarding control-flow block, C is the block setting the default value, and S the switch block
/// itself, We expect one of the following situations:
///   - A -> C or S  and  C -> S
///   - A -> C or D  and  C -> S  D -> S
///   - C -> S and S -> A   A -> S or "out of loop", i.e. S is in a loop, and the guard block doubles as the loop
///   condition
///
/// This builds on the analysis performed for JumpBasic, which fails because there are too many paths
/// to the BRANCHIND, preventing the guards from being interpreted properly.  This class expects to reuse
/// the PathMeld calculation from JumpBasic.
class JumpBasic2 : public JumpBasic {
    Varnode* extravn;      ///< The extra Varnode holding the default value
    PathMeld origPathMeld; ///< The set of paths that produce non-default addresses
    bool checkNormalDominance(void) const;
    virtual bool foldInOneGuard(Funcdata* fd, GuardRecord& guard, JumpTable* jump);

public:
    JumpBasic2(JumpTable* jt) : JumpBasic(jt) {} ///< Constructor
    void initializeStart(const PathMeld& pMeld); ///< Pass in the prior PathMeld calculation
    virtual bool recoverModel(Funcdata* fd, PcodeOp* indop, const JumpModel* previous, uint4 maxtablesize);
    virtual void findUnnormalized(uint4 maxaddsub, uint4 maxleftright, uint4 maxext);
    virtual JumpModel* clone(JumpTable* jt) const;
    virtual void clear(void);
};

/// \brief A basic jump-table model incorporating manual override information
///
/// The list of potential target addresses produced by the BRANCHIND is not recovered by \b this
/// model, but must provided explicitly via setAddresses().
/// The model tries to repurpose some of the analysis that JumpBasic does to recover the switch variable.
/// But it will revert to the trivial model if it can't find a suitable switch variable.
class JumpBasicOverride : public JumpBasic {
    set<Address> adset;        ///< Absolute address table (manually specified)
    vector<uintb> values;      ///< Normalized switch variable values associated with addresses
    vector<Address> addrtable; ///< Address associated with each value
    uintb startingvalue;       ///< Possible start for guessing values that match addresses
    Address normaddress;       ///< Dynamic info for recovering normalized switch variable
    uint8 hash;                ///< if (hash==0) there is no normalized switch (use trivial model)
    bool istrivial;            ///< \b true if we use a trivial value model
    int4 findStartOp(Varnode* vn);
    int4 trialNorm(Funcdata* fd, Varnode* trialvn, uint4 tolerance);
    void setupTrivial(void);
    Varnode* findLikelyNorm(void);
    void clearCopySpecific(void);

public:
    JumpBasicOverride(JumpTable* jt);                  ///< Constructor
    void setAddresses(const vector<Address>& adtable); ///< Manually set the address table for \b this model
    void setNorm(const Address& addr, uintb h) {
        normaddress = addr;
        hash = h;
    } ///< Set the normalized switch variable
    void setStartingValue(uintb val) {
        startingvalue = val;
    } ///< Set the starting value for the normalized range
    virtual bool isOverride(void) const {
        return true;
    }
    virtual int4 getTableSize(void) const {
        return addrtable.size();
    }
    virtual bool recoverModel(Funcdata* fd, PcodeOp* indop, const JumpModel* previous, uint4 maxtablesize);
    virtual void buildAddresses(Funcdata* fd, PcodeOp* indop, vector<Address>& addresstable,
                                vector<LoadTable>* loadpoints, vector<int4>* loadcounts) const;
    // findUnnormalized inherited from JumpBasic
    virtual void buildLabels(Funcdata* fd, vector<Address>& addresstable, vector<uintb>& label,
                             const JumpModel* orig) const;
    // foldInNormalization inherited from JumpBasic
    virtual bool foldInGuards(Funcdata* fd, JumpTable* jump) {
        return false;
    }
    virtual bool sanityCheck(Funcdata* fd, PcodeOp* indop, vector<Address>& addresstable, vector<LoadTable>& loadpoints,
                             vector<int4>* loadcounts) {
        return true;
    }
    virtual JumpModel* clone(JumpTable* jt) const;
    virtual void clear(void);
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
};

class JumpAssistOp;

/// \brief A jump-table model assisted by pseudo-op directives in the code
///
/// This model looks for a special \e jumpassist pseudo-op near the branch site, which contains
/// p-code models describing how to parse a jump-table for case labels and addresses.
/// It views the switch table calculation as a two-stage process:
///    - case2index:    convert the switchvar to an index into a table
///    - index2address: convert the index to an address
///
/// The pseudo-op holds:
///    - the table address, size (number of indices)
///    - exemplar p-code for inverting the case2index part of the calculation
///    - exemplar p-code for calculating index2address
class JumpAssisted : public JumpModel {
    PcodeOp* assistOp;    ///< The \e jumpassist PcodeOp
    JumpAssistOp* userop; ///< The \e jumpassist p-code models
    int4 sizeIndices;     ///< Total number of indices in the table (not including the defaultaddress)
    Varnode* switchvn;    ///< The switch variable
public:
    JumpAssisted(JumpTable* jt) : JumpModel(jt) {
        assistOp = (PcodeOp*)0;
        switchvn = (Varnode*)0;
        sizeIndices = 0;
    } ///< Constructor
      //  virtual ~JumpAssisted(void);
    virtual bool isOverride(void) const {
        return false;
    }
    virtual int4 getTableSize(void) const {
        return sizeIndices + 1;
    }
    virtual bool recoverModel(Funcdata* fd, PcodeOp* indop, const JumpModel* previous, uint4 maxtablesize);
    virtual void buildAddresses(Funcdata* fd, PcodeOp* indop, vector<Address>& addresstable,
                                vector<LoadTable>* loadpoints, vector<int4>* loadcounts) const;
    virtual void findUnnormalized(uint4 maxaddsub, uint4 maxleftright, uint4 maxext) {}
    virtual void buildLabels(Funcdata* fd, vector<Address>& addresstable, vector<uintb>& label,
                             const JumpModel* orig) const;
    virtual Varnode* foldInNormalization(Funcdata* fd, PcodeOp* indop);
    virtual bool foldInGuards(Funcdata* fd, JumpTable* jump);
    virtual bool sanityCheck(Funcdata* fd, PcodeOp* indop, vector<Address>& addresstable, vector<LoadTable>& loadpoints,
                             vector<int4>* loadcounts) {
        return true;
    }
    virtual JumpModel* clone(JumpTable* jt) const;
    virtual void clear(void) {
        assistOp = (PcodeOp*)0;
        switchvn = (Varnode*)0;
    }
};

/// \brief A map from values to control-flow targets within a function
///
/// A JumpTable is attached to a specific CPUI_BRANCHIND and encapsulates all the information necessary
/// to model the indirect jump as a \e switch statement. It knows how to map from specific switch variable
/// values to the destination \e case block and how to label the value.  The table also establishes a
/// \e default target which is either
///   - the \e default case of the switch or
///   - the exit point of the switch
class JumpTable {
public:
    /// \brief Recovery status for a specific JumpTable
    enum RecoveryMode {
        success = 0,       ///< JumpTable is fully recovered
        fail_normal = 1,   ///< Normal failure to recover
        fail_thunk = 2,    ///< Likely \b thunk
        fail_return = 3,   ///< Likely \b return operation
        fail_callother = 4 ///< Address formed by CALLOTHER
    };

private:
    static constexpr uint4 maxaddsub = 1;    ///< Maximum ADDs or SUBs to normalize
    static constexpr uint4 maxleftright = 1; ///< Maximum shifts to normalize
    static constexpr uint4 maxext = 1;       ///< Maximum extensions to normalize
    /// \brief An address table index and its corresponding out-edge
    struct IndexPair {
        int4 blockPosition; ///< Out-edge index for the basic-block
        int4 addressIndex;  ///< Index of address targeting the basic-block
        IndexPair(int4 pos, int4 index) {
            blockPosition = pos;
            addressIndex = index;
        } ///< Constructor
        bool operator<(const IndexPair& op2) const; ///< Compare by position then by index
        static bool compareByPosition(const IndexPair& op1, const IndexPair& op2); ///< Compare just by position
    };
    JumpModel* jmodel;            ///< Current model of how the jump table is implemented in code
    JumpModel* origmodel;         ///< Initial jump table model, which may be incomplete
    vector<Address> addresstable; ///< Raw addresses in the jump-table
    vector<IndexPair> block2addr; ///< Map from basic-blocks to address table index
    vector<uintb> label;          ///< The case label for each explicit target
    vector<LoadTable> loadpoints; ///< Any recovered in-memory data for the jump-table
    Address opaddress;            ///< Absolute address of the BRANCHIND jump
    PcodeOp* indirect;            ///< CPUI_BRANCHIND linked to \b this jump-table
    uintb switchVarConsume;       ///< Bits of the switch variable being consumed
    int4 defaultBlock;            ///< The out-edge corresponding to the \e default switch destination (-1 = undefined)
    int4 lastBlock;               ///< Block out-edge corresponding to last entry in the address table
    int4 recoverCount;            ///< Number of times recovery attempted on \b this table
    uint4 displayFormat;          ///< Display format for integer \e case values
    bool partialTable;            ///< Set to \b true if \b this table is incomplete and needs additional recovery steps
    bool collectloads;            ///< Set to \b true if information about in-memory model data is/should be collected
    bool defaultIsFolded;         ///< The \e default block is the target of a folded CBRANCH (and cannot have a label)
    void saveModel(void);         ///< Save off current model (if any) and prepare for instantiating a new model
    void restoreSavedModel(void); ///< Restore any saved model as the current model
    void clearSavedModel(void);   ///< Clear any saved model
    void recoverModel(Funcdata* fd, const JumpModel* matchModel); ///< Attempt recovery of the jump-table model
    void trivialSwitchOver(void);                                 ///< Switch \b this table over to a trivial model
    bool isThunk(Funcdata* fd) const;                             ///< Return \b true if the function looks like a thunk
    void sanityCheck(Funcdata* fd, vector<int4>* loadpoints);     ///< Perform sanity check on recovered address targets
    int4 block2Position(const FlowBlock* bl) const; ///< Convert a basic-block to an out-edge index from the switch.
    static bool isReachable(PcodeOp* op); ///< Check if the given PcodeOp still seems reachable in its function
public:
    JumpTable(Address ad = Address()); ///< Constructor
    JumpTable(const JumpTable* op2);   ///< Copy constructor
    ~JumpTable(void);                  ///< Destructor
    bool isRecovered(void) const {
        return !addresstable.empty();
    } ///< Return \b true if a model has been recovered
    bool isLabelled(void) const {
        return !label.empty();
    } ///< Return \b true if \e case labels are computed
    /// Returns whether the current jump model represents a manual override.
    bool isOverride(void) const {
        return jmodel != nullptr && jmodel->isOverride();
    }
    bool isPartial(void) const {
        return partialTable;
    } ///< Return \b true if \b this is a partial table needing more recovery
    void markComplete(void) {
        partialTable = false;
    } ///< Mark whatever is recovered so far as the complete table
    int4 numEntries(void) const {
        return addresstable.size();
    } ///< Return the size of the address table for \b this jump-table
    uintb getSwitchVarConsume(void) const {
        return switchVarConsume;
    } ///< Get bits of switch variable consumed by \b this table
    int4 getDefaultBlock(void) const {
        return defaultBlock;
    } ///< Get the out-edge corresponding to the \e default switch destination
    const Address& getOpAddress(void) const {
        return opaddress;
    } ///< Get the address of the BRANCHIND for the switch
    PcodeOp* getIndirectOp(void) const {
        return indirect;
    } ///< Get the BRANCHIND PcodeOp
    void setIndirectOp(PcodeOp* ind) {
        opaddress = ind->getAddr();
        indirect = ind;
    } ///< Set the BRANCHIND PcodeOp
    uint4 getDisplayFormat(void) const {
        return displayFormat;
    } ///< Get the display format for integer cases
    void setDisplayFormat(uint4 format) {
        displayFormat = format;
    } ///< Set the display format to use for integer case values
    void setOverride(const vector<Address>& addrtable, const Address& naddr, uintb h, uintb sv);
    int4 numIndicesByBlock(const FlowBlock* bl) const;
    int4 getIndexByBlock(const FlowBlock* bl, int4 i) const;
    Address getAddressByIndex(int4 i) const {
        return addresstable[i];
    } ///< Get the i-th address table entry
    int4 getRecoverCount(void) const {
        return recoverCount;
    } ///< Get number of times a recovery has been attempted
    void incrementRecoveryCount(void) {
        recoverCount += 1;
    } ///< Record that another round of recovery is being attempted
    void setLastAsDefault(void); ///< Set the \e default jump-table target to be the last address in the table
    void setDefaultBlock(int4 bl) {
        defaultBlock = bl;
    } ///< Set out-edge of the switch destination considered to be \e default
    void setLoadCollect(bool val) {
        collectloads = val;
    } ///< Set whether LOAD records should be collected
    void setFoldedDefault(void) {
        defaultIsFolded = true;
    } ///< Mark that the \e default block is a folded CBRANCH target
    bool hasFoldedDefault(void) const {
        return defaultIsFolded;
    } ///< Return \b true if the \e default block is a folded CBRANCH target
    void addBlockToSwitch(BlockBasic* bl, uintb lab); ///< Force a given basic-block to be a switch destination
    void switchOver(const FlowInfo& flow);            ///< Convert absolute addresses to block indices
    uintb getLabelByIndex(int4 index) const {
        return label[index];
    } ///< Given a \e case index, get its label
    void foldInNormalization(Funcdata* fd); ///< Hide the normalization code for the switch
    bool foldInGuards(Funcdata* fd) {
        return jmodel->foldInGuards(fd, this);
    } ///< Hide any guard code for \b this switch
    void recoverAddresses(Funcdata* fd);   ///< Recover the raw jump-table addresses (the address table)
    void recoverMultistage(Funcdata* fd);  ///< Recover jump-table addresses keeping track of a possible previous stage
    void matchModel(Funcdata* fd);         ///< Try to match JumpTable model to the existing function
    void recoverLabels(Funcdata* fd);      ///< Recover the case labels for \b this jump-table
    bool checkForMultistage(Funcdata* fd); ///< Check if this jump-table requires an additional recovery stage
    void clear(void);                      ///< Clear instance specific data for \b this jump-table
    void encode(Encoder& encoder) const;   ///< Encode \b this jump-table as a \<jumptable> element
    void decode(Decoder& decoder);         ///< Decode \b this jump-table from a \<jumptable> element
};

/// \param op2 is the other IndexPair to compare with \b this
/// \return \b true if \b this is ordered before the other IndexPair
inline bool JumpTable::IndexPair::operator<(const IndexPair& op2) const

{
    if (blockPosition != op2.blockPosition)
        return (blockPosition < op2.blockPosition);
    return (addressIndex < op2.addressIndex);
}

/// \param op1 is the first IndexPair to compare
/// \param op2 is the second IndexPair to compare
/// \return \b true if op1 is ordered before op2
inline bool JumpTable::IndexPair::compareByPosition(const IndexPair& op1, const IndexPair& op2)

{
    return (op1.blockPosition < op2.blockPosition);
}

#endif

} // namespace ghidra

namespace ghidra {
// Implementation bodies co-located from: rangeutil.cppm (CircleRange and ValueSet)
// Port provenance: mechanically copied from Ghidra/Features/Decompiler/src/decompile/cpp/rangeutil.cc.
// The implementation is preserved from the original native decompiler source.
/* ###
 * IP: GHIDRA
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

const char CircleRange::arrange[] = "gcgbegdagggggggeggggcgbggggggggcdfgggggggegdggggbgggfggggcgbegda";

/// All the instantiations where left == right represent the same set. We
/// normalize the representation so we can compare sets easily.
void CircleRange::normalize(void)

{
    if (left == right) {
        if (step != 1)
            left = left % step;
        else
            left = 0;
        right = left;
    }
}

/// This method \b only works if \b step is 1
void CircleRange::complement(void)

{
    if (isempty) {
        left = 0;
        right = 0;
        isempty = false;
        return;
    }
    if (left == right) {
        isempty = true;
        return;
    }
    uintb tmp = left;
    left = right;
    right = tmp;
}

/// If the original range contained
///   - 0 and 1   => the new range is [0,2)
///   - 0 only    => the new range is [0,1)
///   - 1 only    => the new range is [1,2)
///   - neither 0 or 1  =>  the new range is empty
///
/// \return \b true if the range contains both 0 and 1
bool CircleRange::convertToBoolean(void)

{
    if (isempty)
        return false;
    bool contains_zero = contains(0);
    bool contains_one = contains(1);
    mask = 0xff;
    step = 1;
    if (contains_zero && contains_one) {
        left = 0;
        right = 2;
        isempty = false;
        return true;
    } else if (contains_zero) {
        left = 0;
        right = 1;
        isempty = false;
    } else if (contains_one) {
        left = 1;
        right = 2;
        isempty = false;
    } else
        isempty = true;
    return false;
}

/// \brief  Recalculate range based on new stride
///
/// Restrict a left/right specified range to a new stride, given the step and
/// remainder it needs to match. This assumes the specified range is not empty.
/// \param mask is the domain mask
/// \param step is the new stride
/// \param oldStep is the original step (always smaller)
/// \param rem is the given remainder to match
/// \param myleft is a reference to the left boundary of the specified range
/// \param myright is a reference to the right boundary of the specified range
/// \return \b true if result is empty
bool CircleRange::newStride(uintb mask, int4 step, int4 oldStep, uint4 rem, uintb& myleft, uintb& myright)

{
    if (oldStep != 1) {
        uint4 oldRem = (uint4)(myleft % oldStep);
        if (oldRem != (rem % oldStep))
            return true; // Step is completely off
    }
    bool origOrder = (myleft < myright);
    uint4 leftRem = (uint4)(myleft % step);
    uint4 rightRem = (uint4)(myright % step);
    if (leftRem > rem)
        myleft += rem + step - leftRem;
    else
        myleft += rem - leftRem;

    if (rightRem > rem)
        myright += rem + step - rightRem;
    else
        myright += rem - rightRem;
    myleft &= mask;
    myright &= mask;

    bool newOrder = (myleft < myright);
    if (origOrder != newOrder)
        return true;

    return false; // not empty
}

/// \brief Make \b this range fit in a new domain
///
/// Truncate any part of the range outside of the new domain.
/// If the original range is completely outside of the new domain,
/// return \b true (empty). Step information is preserved.
/// \param newMask is the mask for the new domain
/// \param newStep is the step associated with the range
/// \param myleft is a reference to the left edge of the range to fit
/// \param myright is a reference to the right edge of the range to fit
/// \return \b true if the truncated domain is empty
bool CircleRange::newDomain(uintb newMask, int4 newStep, uintb& myleft, uintb& myright)

{
    uintb rem;
    if (newStep != 1)
        rem = myleft % newStep;
    else
        rem = 0;
    if (myleft > newMask) {
        if (myright > newMask) { // Both bounds out of range of newMask
            if (myleft < myright)
                return true; // Old range is completely out of bounds of new mask
            myleft = rem;
            myright = rem; // Old range contained everything in newMask
            return false;
        }
        myleft = rem; // Take everything up to left edge of new range
    }
    if (myright > newMask) {
        myright = rem; // Take everything up to right edge of new range
    }
    if (myleft == myright) {
        myleft = rem; // Normalize the everything
        myright = rem;
    }
    return false; // not empty
}

/// Give specific left/right boundaries and step information.
/// The first element in the set is given left boundary. The sequence
/// then proceeds by the given \e step up to (but not including) the given
/// right boundary.  Care should be taken to make sure the remainders of the
/// left and right boundaries modulo the step are equal.
/// \param lft is the left boundary of the range
/// \param rgt is the right boundary of the range
/// \param size is the domain size in bytes (1,2,4,8,..)
/// \param stp is the desired step (1,2,4,8,..)
CircleRange::CircleRange(uintb lft, uintb rgt, int4 size, int4 stp)

{
    mask = calc_mask(size);
    step = stp;
    left = lft & mask;
    right = rgt & mask;
    isempty = false;
}

/// The range contains only a single integer, 0 or 1, depending on the boolean parameter.
/// \param val is the boolean parameter
CircleRange::CircleRange(bool val)

{
    mask = 0xff;
    step = 1;
    left = val ? 1 : 0;
    right = val + 1;
    isempty = false;
}

/// A size specifies the number of bytes (*8 to get number of bits) in the mask.
/// The stride is assumed to be 1.
/// \param val is the single value
/// \param size is the size of the mask in bytes
CircleRange::CircleRange(uintb val, int4 size)

{
    mask = calc_mask(size);
    step = 1;
    left = val;
    right = (left + 1) & mask;
    isempty = false;
}

/// \param lft is the left boundary of the range
/// \param rgt is the right boundary of the range
/// \param size is the size of the range domain in bytes
/// \param stp is the step/stride of the range
void CircleRange::setRange(uintb lft, uintb rgt, int4 size, int4 stp)

{
    mask = calc_mask(size);
    left = lft & mask;
    right = rgt & mask;
    step = stp;
    isempty = false;
}

/// A size specifies the number of bytes (*8 to get number of bits) in the mask.
/// The stride is assumed to be 1.
/// \param val is the single value
/// \param size is the size of the mask in bytes
void CircleRange::setRange(uintb val, int4 size)

{
    mask = calc_mask(size);
    step = 1;
    left = val;
    right = (left + 1) & mask;
    isempty = false;
}

/// Make a range of values that holds everything.
/// \param size is the size (in bytes) of the range
void CircleRange::setFull(int4 size)

{
    mask = calc_mask(size);
    step = 1;
    left = 0;
    right = 0;
    isempty = false;
}

/// \return the number of integers contained in this range
uintb CircleRange::getSize(void) const

{
    if (isempty)
        return 0;
    uintb val;
    if (left < right)
        val = (right - left) / step;
    else {
        val = (mask - (left - right) + step) / step;
        if (val == 0) { // This is an overflow, when all uintb values are in the range
            val = mask; // We lie by one, which shouldn't matter for our jumptable application
            if (step > 1) {
                val = val / step;
                val += 1;
            }
        }
    }
    return val;
}

/// In this context, the information content of a value is the index (+1) of the
/// most significant non-zero bit (of the absolute value). This routine returns
/// the maximum information across all values in the range.
/// \return the maximum information
int4 CircleRange::getMaxInfo(void) const

{
    uintb halfPoint = mask ^ (mask >> 1);
    if (contains(halfPoint))
        return 8 * sizeof(uintb) - count_leading_zeros(halfPoint);
    int4 sizeLeft, sizeRight;
    if ((halfPoint & left) == 0)
        sizeLeft = count_leading_zeros(left);
    else
        sizeLeft = count_leading_zeros(~left & mask);
    if ((halfPoint & right) == 0)
        sizeRight = count_leading_zeros(right);
    else
        sizeRight = count_leading_zeros(~right & mask);
    int4 size1 = 8 * sizeof(uintb) - (sizeRight < sizeLeft ? sizeRight : sizeLeft);
    return size1;
}

/// \param op2 is the specific range to test for containment.
/// \return \b true if \b this contains the interval \b op2
bool CircleRange::contains(const CircleRange& op2) const

{
    if (isempty)
        return op2.isempty;
    if (op2.isempty)
        return true;
    if (step > op2.step) {
        // This must have a smaller or equal step to op2 or containment is impossible
        // except in the corner case where op2 consists of a single element (its step is meaningless)
        if (!op2.isSingle())
            return false;
    }
    if (left == right)
        return true;
    if (op2.left == op2.right)
        return false;
    if (left % step != op2.left % step)
        return false; // Wrong phase
    if (left == op2.left && right == op2.right)
        return true;

    char overlapCode = encodeRangeOverlaps(left, right, op2.left, op2.right);

    if (overlapCode == 'c')
        return true;
    if (overlapCode == 'b' && (right == op2.right))
        return true;
    return false;

    // Missing one case where op2.step > this->step, and the boundaries don't show containment,
    // but there is containment because the lower step size UP TO right still contains the edge points
}

/// Check if a specific integer is a member of \b this range.
/// \param val is the specific integer
/// \return \b true if it is contained in \b this
bool CircleRange::contains(uintb val) const

{
    if (isempty)
        return false;
    if (step != 1) {
        if ((left % step) != (val % step))
            return false; // Phase is wrong
    }
    if (left < right) {
        if (val < left)
            return false;
        if (right <= val)
            return false;
    } else if (right < left) {
        if (val < right)
            return true;
        if (val >= left)
            return true;
        return false;
    }
    return true;
}

/// Set \b this to the union of \b this and \b op2 as a single interval.
/// Return 0 if the result is valid.
/// Return 2 if the union is two pieces.
/// If result is not zero, \b this is not modified.
/// \param op2 is the range to union with
/// \return the result code
int4 CircleRange::circleUnion(const CircleRange& op2)

{
    if (op2.isempty)
        return 0;
    if (isempty) {
        *this = op2;
        return 0;
    }
    if (mask != op2.mask)
        return 2; // Cannot do proper union with different domains
    uintb aRight = right;
    uintb bRight = op2.right;
    int4 newStep = step;
    if (step < op2.step) {
        if (isSingle()) {
            newStep = op2.step;
            aRight = (left + newStep) & mask;
        } else
            return 2;
    } else if (op2.step < step) {
        if (op2.isSingle()) {
            newStep = step;
            bRight = (op2.left + newStep) & mask;
        } else
            return 2;
    }
    uintb rem;
    if (newStep != 1) {
        rem = left % newStep;
        if (rem != (op2.left % newStep))
            return 2;
    } else
        rem = 0;
    if ((left == aRight) || (op2.left == bRight)) {
        left = rem;
        right = rem;
        step = newStep;
        return 0;
    }

    char overlapCode = encodeRangeOverlaps(left, aRight, op2.left, bRight);
    switch (overlapCode) {
        case 'a': // order (l r op2.l op2.r)
        case 'f': // order (op2.l op2.r l r)
            if (aRight == op2.left) {
                right = bRight;
                step = newStep;
                return 0;
            }
            if (left == bRight) {
                left = op2.left;
                right = aRight;
                step = newStep;
                return 0;
            }
            return 2; // 2 pieces;
        case 'b':     // order (l op2.l r op2.r)
            right = bRight;
            step = newStep;
            return 0;
        case 'c': // order (l op2.l op2.r r)
            right = aRight;
            step = newStep;
            return 0;
        case 'd': // order (op2.l l r op2.r)
            left = op2.left;
            right = bRight;
            step = newStep;
            return 0;
        case 'e': // order (op2.l l op2.r r)
            left = op2.left;
            right = aRight;
            step = newStep;
            return 0;
        case 'g': // either impossible or covers whole circle
            left = rem;
            right = rem;
            step = newStep;
            return 0; // entire circle is covered
    }
    return -1; // Never reach here
}

/// Turn \b this into a range that contains both the original range and
/// the other given range. The resulting range may contain values that were in neither
/// of the original ranges (not a strict union). But the number of added values will be
/// minimal. This method will create a range with step if the input ranges hold single values
/// and the distance between them is a power of 2 and less or equal than a given bound.
/// \param op2 is the other given range to combine with \b this
/// \param maxStep is the step bound that can be induced for a container with two singles
/// \return \b true if the container is everything (full)
bool CircleRange::minimalContainer(const CircleRange& op2, int4 maxStep)

{
    if (isSingle() && op2.isSingle()) {
        uintb min, max;
        if (getMin() < op2.getMin()) {
            min = getMin();
            max = op2.getMin();
        } else {
            min = op2.getMin();
            max = getMin();
        }
        uintb diff = max - min;
        if (diff > 0 && diff <= maxStep) {
            if (leastsigbit_set(diff) == mostsigbit_set(diff)) {
                step = (int4)diff;
                left = min;
                right = (max + step) & mask;
                return false;
            }
        }
    }

    uintb aRight = right - step + 1; // Treat original ranges as having step=1
    uintb bRight = op2.right - op2.step + 1;
    step = 1;
    mask |= op2.mask;
    uintb vacantSize1, vacantSize2;

    char overlapCode = encodeRangeOverlaps(left, aRight, op2.left, bRight);
    switch (overlapCode) {
        case 'a': // order (l r op2.l op2.r)
            vacantSize1 = left + (mask - bRight) + 1;
            vacantSize2 = op2.left - aRight;
            if (vacantSize1 < vacantSize2) {
                left = op2.left;
                right = aRight;
            } else {
                right = bRight;
            }
            break;
        case 'f': // order (op2.l op2.r l r)
            vacantSize1 = op2.left + (mask - aRight) + 1;
            vacantSize2 = left - bRight;
            if (vacantSize1 < vacantSize2) {
                right = bRight;
            } else {
                left = op2.left;
                right = aRight;
            }
            break;
        case 'b': // order (l op2.l r op2.r)
            right = bRight;
            break;
        case 'c': // order (l op2.l op2.r r)
            right = aRight;
            break;
        case 'd': // order (op2.l l r op2.r)
            left = op2.left;
            right = bRight;
            break;
        case 'e': // order (op2.l l op2.r r)
            left = op2.left;
            right = aRight;
            break;
        case 'g':     // order (l op2.r op2.l r)
            left = 0; // Entire circle is covered
            right = 0;
            break;
    }
    normalize();
    return (left == right);
}

/// Convert range to its complement.  The step is automatically converted to 1 first.
/// \return the original step size
int4 CircleRange::invert(void)

{
    int4 res = step;
    step = 1;
    complement();
    return res;
}

/// Set \b this to the intersection of \b this and \b op2 as a
/// single interval if possible.
/// Return 0 if the result is valid
/// Return 2 if the intersection is two pieces
/// If result is not zero, \b this is not modified
/// \param op2 is the second range
/// \return the intersection code
int4 CircleRange::intersect(const CircleRange& op2)

{
    int4 retval, newStep;
    uintb newMask, myleft, myright, op2left, op2right;

    if (isempty)
        return 0; // Intersection with empty is empty
    if (op2.isempty) {
        isempty = true;
        return 0;
    }
    myleft = left;
    myright = right;
    op2left = op2.left;
    op2right = op2.right;
    if (step < op2.step) {
        newStep = op2.step;
        uint4 rem = (uint4)(op2left % newStep);
        if (newStride(mask, newStep, step, rem, myleft, myright)) { // Increase the smaller stride
            isempty = true;
            return 0;
        }
    } else if (op2.step < step) {
        newStep = step;
        uint4 rem = (uint4)(myleft % newStep);
        if (newStride(op2.mask, newStep, op2.step, rem, op2left, op2right)) {
            isempty = true;
            return 0;
        }
    } else
        newStep = step;
    newMask = mask & op2.mask;
    if (mask != newMask) {
        if (newDomain(newMask, newStep, myleft, myright)) {
            isempty = true;
            return 0;
        }
    } else if (op2.mask != newMask) {
        if (newDomain(newMask, newStep, op2left, op2right)) {
            isempty = true;
            return 0;
        }
    }
    if (myleft == myright) { // Intersect with this everything
        left = op2left;
        right = op2right;
        retval = 0;
    } else if (op2left == op2right) { // Intersect with op2 everything
        left = myleft;
        right = myright;
        retval = 0;
    } else {
        char overlapCode = encodeRangeOverlaps(myleft, myright, op2left, op2right);
        switch (overlapCode) {
            case 'a': // order (l r op2.l op2.r)
            case 'f': // order (op2.l op2.r l r)
                isempty = true;
                retval = 0; // empty set
                break;
            case 'b': // order (l op2.l r op2.r)
                left = op2left;
                right = myright;
                if (left == right)
                    isempty = true;
                retval = 0;
                break;
            case 'c': // order (l op2.l op2.r r)
                left = op2left;
                right = op2right;
                retval = 0;
                break;
            case 'd': // order (op2.l l r op2.r)
                left = myleft;
                right = myright;
                retval = 0;
                break;
            case 'e': // order (op2.l l op2.r r)
                left = myleft;
                right = op2right;
                if (left == right)
                    isempty = true;
                retval = 0;
                break;
            case 'g': // order (l op2.r op2.l r)
                if (myleft == op2right) {
                    left = op2left;
                    right = myright;
                    if (left == right)
                        isempty = true;
                    retval = 0;
                } else if (op2left == myright) {
                    left = myleft;
                    right = op2right;
                    if (left == right)
                        isempty = true;
                    retval = 0;
                } else
                    retval = 2; // 2 pieces
                break;
            default:
                retval = 2; // Will never reach here
                break;
        }
    }
    if (retval != 0)
        return retval;
    mask = newMask;
    step = newStep;
    return 0;
}

/// Try to create a range given a value that is not necessarily a valid mask.
/// If the mask is valid, range is set to all possible values that whose non-zero
/// bits are contained in the mask. If the mask is invalid, \b this range is  not modified.
/// \param nzmask is the putative mask
/// \param size is a maximum size (in bytes) for the mask
/// \return \b true if the mask is valid
bool CircleRange::setNZMask(uintb nzmask, int4 size)

{
    int4 trans = bit_transitions(nzmask, size);
    if (trans > 2)
        return false; // Too many transitions to form a valid range
    bool hasstep = ((nzmask & 1) == 0);
    if ((!hasstep) && (trans == 2))
        return false; // Two sections of non-zero bits
    isempty = false;
    if (trans == 0) {
        mask = calc_mask(size);
        if (hasstep) { // All zeros
            step = 1;
            left = 0;
            right = 1; // Range containing only zero
        } else {       // All ones
            step = 1;
            left = 0;
            right = 0; // Everything
        }
        return true;
    }
    int4 shift = leastsigbit_set(nzmask);
    step = 1;
    step <<= shift;
    mask = calc_mask(size);
    left = 0;
    right = (nzmask + step) & mask;
    return true;
}

/// This method changes the step for \b this range, i.e. elements are removed.
/// The boundaries of the range do not change except for the remainder modulo the new step.
/// \param newStep is the new step amount
/// \param rem is the desired phase (remainder of the values modulo the step)
void CircleRange::setStride(int4 newStep, uintb rem)

{
    bool iseverything = (!isempty) && (left == right);
    if (newStep == step)
        return;
    uintb aRight = right - step;
    step = newStep;
    if (step == 1)
        return; // No remainder to fill in
    uintb curRem = left % step;
    left = (left - curRem) + rem;
    curRem = aRight % step;
    aRight = (aRight - curRem) + rem;
    right = aRight + step;
    if ((!iseverything) && (left == right))
        isempty = true;
}

/// \param opc is the OpCode to pull the range back through
/// \param inSize is the storage size in bytes of the resulting input
/// \param outSize is the storage size in bytes of the range to pull-back
/// \return \b true if a valid range is formed in the pull-back
bool CircleRange::pullBackUnary(OpCode opc, int4 inSize, int4 outSize)

{
    uintb val;
    // If there is nothing in the output set, no input will map to it
    if (isempty)
        return true;

    switch (opc) {
        case CPUI_BOOL_NEGATE:
            if (convertToBoolean())
                break;       // Both outputs possible => both inputs possible
            left = left ^ 1; // Flip the boolean range
            right = left + 1;
            break;
        case CPUI_COPY:
            break; // Identity transform on range
        case CPUI_INT_2COMP:
            val = (~left + 1 + step) & mask;
            left = (~right + 1 + step) & mask;
            right = val;
            break;
        case CPUI_INT_NEGATE:
            val = (~left + step) & mask;
            left = (~right + step) & mask;
            right = val;
            break;
        case CPUI_INT_ZEXT: {
            val = calc_mask(inSize); // (smaller) input mask
            uintb rem = left % step;
            CircleRange zextrange;
            zextrange.left = rem;
            zextrange.right = val + 1 + rem; // Biggest possible range of ZEXT
            zextrange.mask = mask;
            zextrange.step = step; // Keep the same stride
            zextrange.isempty = false;
            if (0 != intersect(zextrange))
                return false;
            left &= val;
            right &= val;
            mask &= val; // Preserve the stride
            break;
        }
        case CPUI_INT_SEXT: {
            val = calc_mask(inSize); // (smaller) input mask
            uintb rem = left & step;
            CircleRange sextrange;
            sextrange.left = val ^ (val >> 1); // High order bit for (small) input space
            sextrange.left += rem;
            sextrange.right = sign_extend(sextrange.left, inSize, outSize);
            sextrange.mask = mask;
            sextrange.step = step; // Keep the same stride
            sextrange.isempty = false;
            if (sextrange.intersect(*this) != 0)
                return false;
            else {
                if (!sextrange.isEmpty())
                    return false;
                else {
                    left &= val;
                    right &= val;
                    mask &= val; // Preserve the stride
                }
            }
            break;
        }
        default:
            return false;
    }
    return true;
}

/// \param opc is the OpCode to pull the range back through
/// \param val is the constant value of the other input parameter (if present)
/// \param slot is the slot of the input variable whose range gets produced
/// \param inSize is the storage size in bytes of the resulting input
/// \param outSize is the storage size in bytes of the range to pull-back
/// \return \b true if a valid range is formed in the pull-back
bool CircleRange::pullBackBinary(OpCode opc, uintb val, int4 slot, int4 inSize, int4 outSize)

{
    bool yescomplement;
    bool bothTrueFalse;

    // If there is nothing in the output set, no input will map to it
    if (isempty)
        return true;

    switch (opc) {
        case CPUI_INT_EQUAL:
            bothTrueFalse = convertToBoolean();
            mask = calc_mask(inSize);
            if (bothTrueFalse)
                break; // All possible outs => all possible ins
            yescomplement = (left == 0);
            left = val;
            right = (val + 1) & mask;
            if (yescomplement)
                complement();
            break;
        case CPUI_INT_NOTEQUAL:
            bothTrueFalse = convertToBoolean();
            mask = calc_mask(inSize);
            if (bothTrueFalse)
                break; // All possible outs => all possible ins
            yescomplement = (left == 0);
            left = (val + 1) & mask;
            right = val;
            if (yescomplement)
                complement();
            break;
        case CPUI_INT_LESS:
            bothTrueFalse = convertToBoolean();
            mask = calc_mask(inSize);
            if (bothTrueFalse)
                break; // All possible outs => all possible ins
            yescomplement = (left == 0);
            if (slot == 0) {
                if (val == 0)
                    isempty = true; // X < 0  is always false
                else {
                    left = 0;
                    right = val;
                }
            } else {
                if (val == mask)
                    isempty = true; // 0xffff < X  is always false
                else {
                    left = (val + 1) & mask;
                    right = 0;
                }
            }
            if (yescomplement)
                complement();
            break;
        case CPUI_INT_LESSEQUAL:
            bothTrueFalse = convertToBoolean();
            mask = calc_mask(inSize);
            if (bothTrueFalse)
                break; // All possible outs => all possible ins
            yescomplement = (left == 0);
            if (slot == 0) {
                left = 0;
                right = (val + 1) & mask;
            } else {
                left = val;
                right = 0;
            }
            if (yescomplement)
                complement();
            break;
        case CPUI_INT_SLESS:
            bothTrueFalse = convertToBoolean();
            mask = calc_mask(inSize);
            if (bothTrueFalse)
                break; // All possible outs => all possible ins
            yescomplement = (left == 0);
            if (slot == 0) {
                if (val == (mask >> 1) + 1)
                    isempty = true; // X < -infinity, is always false
                else {
                    left = (mask >> 1) + 1; // -infinity
                    right = val;
                }
            } else {
                if (val == (mask >> 1))
                    isempty = true; // infinity < X, is always false
                else {
                    left = (val + 1) & mask;
                    right = (mask >> 1) + 1; // -infinity
                }
            }
            if (yescomplement)
                complement();
            break;
        case CPUI_INT_SLESSEQUAL:
            bothTrueFalse = convertToBoolean();
            mask = calc_mask(inSize);
            if (bothTrueFalse)
                break; // All possible outs => all possible ins
            yescomplement = (left == 0);
            if (slot == 0) {
                left = (mask >> 1) + 1; // -infinity
                right = (val + 1) & mask;
            } else {
                left = val;
                right = (mask >> 1) + 1; // -infinity
            }
            if (yescomplement)
                complement();
            break;
        case CPUI_INT_CARRY:
            bothTrueFalse = convertToBoolean();
            mask = calc_mask(inSize);
            if (bothTrueFalse)
                break; // All possible outs => all possible ins
            yescomplement = (left == 0);
            if (val == 0)
                isempty = true; // Nothing carries adding zero
            else {
                left = ((mask - val) + 1) & mask;
                right = 0;
            }
            if (yescomplement)
                complement();
            break;
        case CPUI_INT_ADD:
            left = (left - val) & mask;
            right = (right - val) & mask;
            break;
        case CPUI_INT_SUB:
            if (slot == 0) {
                left = (left + val) & mask;
                right = (right + val) & mask;
            } else {
                left = (val - left) & mask;
                right = (val - right) & mask;
            }
            break;
        case CPUI_INT_RIGHT: {
            if (step == 1) {
                uintb rightBound = (calc_mask(inSize) >> val) + 1; // The maximal right bound
                if (((left >= rightBound) && (right >= rightBound) && (left >= right)) ||
                    ((left == 0) && (right >= rightBound)) || (left == right)) {
                    // covers everything in range of shift
                    left = 0; // So domain is everything
                    right = 0;
                } else {
                    if (left > rightBound)
                        left = rightBound;
                    if (right > rightBound)
                        right = 0;
                    left = (left << val) & mask;
                    right = (right << val) & mask;
                    if (left == right)
                        isempty = true;
                }
            } else
                return false;
            break;
        }
        case CPUI_INT_SRIGHT: {
            if (step == 1) {
                uintb rightb = calc_mask(inSize);
                uintb leftb = rightb >> (val + 1);
                rightb = leftb ^ rightb; // Smallest negative possible
                leftb += 1;              // Biggest positive (+1) possible
                if (((left >= leftb) && (left <= rightb) && (right >= leftb) && (right <= rightb) && (left >= right)) ||
                    (left == right)) {
                    // covers everything in range of shift
                    left = 0; // So domain is everything
                    right = 0;
                } else {
                    if ((left > leftb) && (left < rightb))
                        left = leftb;
                    if ((right > leftb) && (right < rightb))
                        right = rightb;
                    left = (left << val) & mask;
                    right = (right << val) & mask;
                    if (left == right)
                        isempty = true;
                }
            } else
                return false;
            break;
        }
        default:
            return false;
    }
    return true;
}

/// The pull-back is performed through a given p-code \b op and set \b this
/// to the resulting range (if possible).
/// If there is a single unknown input, and the set of values
/// for this input that cause the output of \b op to fall
/// into \b this form a range, then set \b this to the
/// range (the "pullBack") and return the unknown varnode.
/// Return null otherwise.
///
/// We may know something about the input varnode in the form of its NZMASK, which can further
/// restrict the range we return.  If \b usenzmask is true, and NZMASK forms a range, intersect
/// \b this with the result.
///
/// If there is Symbol markup on any constant passed into the op, pass that information back.
/// \param op is the given PcodeOp
/// \param constMarkup is the reference for passing back the constant relevant to the pull-back
/// \param usenzmask specifies whether to use the NZMASK
/// \return the input Varnode or NULL
Varnode* CircleRange::pullBack(PcodeOp* op, Varnode** constMarkup, bool usenzmask)

{
    Varnode* res;

    if (op->numInput() == 1) {
        res = op->getIn(0);
        if (res->isConstant())
            return (Varnode*)0;
        if (!pullBackUnary(op->code(), res->getSize(), op->getOut()->getSize()))
            return (Varnode*)0;
    } else if (op->numInput() == 2) {
        Varnode* constvn;
        uintb val;
        // Find non-constant varnode input, and slot
        // Make sure second input is constant
        int4 slot = 0;
        res = op->getIn(slot);
        constvn = op->getIn(1 - slot);
        if (res->isConstant()) {
            slot = 1;
            constvn = res;
            res = op->getIn(slot);
            if (res->isConstant())
                return (Varnode*)0;
        } else if (!constvn->isConstant())
            return (Varnode*)0;
        val = constvn->getOffset();
        OpCode opc = op->code();
        if (!pullBackBinary(opc, val, slot, res->getSize(), op->getOut()->getSize())) {
            if (usenzmask && opc == CPUI_SUBPIECE && val == 0) {
                // If everything we are truncating is known to be zero, we may still have a range
                int4 msbset = mostsigbit_set(res->getNZMask());
                msbset = (msbset + 8) / 8;
                if (op->getOut()->getSize() < msbset) // Some bytes we are chopping off might not be zero
                    return (Varnode*)0;
                else {
                    mask = calc_mask(res->getSize()); // Keep the range but make the mask bigger
                    // If the range wraps (left>right) then, increasing the mask adds all the new space into
                    // the range, and it would be an inaccurate pullback by itself, but with the nzmask intersection
                    // all the new space will get intersected away again.
                }
            } else
                return (Varnode*)0;
        }
        if (constvn->getSymbolEntry() != (SymbolEntry*)0)
            *constMarkup = constvn;
    } else // Neither unary or binary
        return (Varnode*)0;

    if (usenzmask) {
        CircleRange nzrange;
        if (!nzrange.setNZMask(res->getNZMask(), res->getSize()))
            return res;
        intersect(nzrange);
        // If the intersect does not succeed (i.e. produces 2 pieces) the original range is
        // preserved and we still consider this pullback successful.
    }
    return res;
}

/// Push all values in the given range through a p-code operator.
/// If the output set of values forms a range, then set \b this to the range and return \b true.
/// \param opc is the given p-code operator
/// \param in1 is the given input range
/// \param inSize is the storage space in bytes for the input
/// \param outSize is the storage space in bytes for the output
/// \return \b true if the result is known and forms a range
bool CircleRange::pushForwardUnary(OpCode opc, const CircleRange& in1, int4 inSize, int4 outSize)

{
    if (in1.isempty) {
        isempty = true;
        return true;
    }
    switch (opc) {
        case CPUI_CAST:
        case CPUI_COPY:
            *this = in1;
            break;
        case CPUI_INT_ZEXT:
            isempty = false;
            step = in1.step;
            mask = calc_mask(outSize);
            if (in1.left == in1.right) {
                left = in1.left % step;
                right = in1.mask + 1 + left;
            } else {
                left = in1.left;
                right = (in1.right - in1.step) & in1.mask;
                if (right < left)
                    return false; // Extending causes 2 pieces
                right += step;    // Impossible for it to wrap with bigger mask
            }
            break;
        case CPUI_INT_SEXT:
            isempty = false;
            step = in1.step;
            mask = calc_mask(outSize);
            if (in1.left == in1.right) {
                uintb rem = in1.left % step;
                right = calc_mask(inSize) >> 1;
                left = (calc_mask(outSize) ^ right) + rem;
                right = right + 1 + rem;
            } else {
                left = sign_extend(in1.left, inSize, outSize);
                right = sign_extend((in1.right - in1.step) & in1.mask, inSize, outSize);
                if ((intb)right < (intb)left)
                    return false; // Extending causes 2 pieces
                right = (right + step) & mask;
            }
            break;
        case CPUI_INT_2COMP:
            isempty = false;
            step = in1.step;
            mask = in1.mask;
            right = (~in1.left + 1 + step) & mask;
            left = (~in1.right + 1 + step) & mask;
            normalize();
            break;
        case CPUI_INT_NEGATE:
            isempty = false;
            step = in1.step;
            mask = in1.mask;
            left = (~in1.right + step) & mask;
            right = (~in1.left + step) & mask;
            normalize();
            break;
        case CPUI_BOOL_NEGATE:
        case CPUI_FLOAT_NAN:
            isempty = false;
            mask = 0xff;
            step = 1;
            left = 0;
            right = 2;
            break;
        default:
            return false;
    }
    return true;
}

/// \brief Push \b this range forward through a binary operation
///
/// Push all values in the given ranges through a binary p-code operator.
/// If the output set of values forms a range, then set \b this to the range and return \b true.
/// \param opc is the given p-code operator
/// \param in1 is the first given input range
/// \param in2 is the second given input range
/// \param inSize is the storage space in bytes for the input
/// \param outSize is the storage space in bytes for the output
/// \param maxStep is the maximum to allow step to grow via multiplication
/// \return \b true if the result is known and forms a range
bool CircleRange::pushForwardBinary(OpCode opc, const CircleRange& in1, const CircleRange& in2, int4 inSize,
                                    int4 outSize, int4 maxStep)

{
    if (in1.isempty || in2.isempty) {
        isempty = true;
        return true;
    }
    switch (opc) {
        case CPUI_PTRSUB:
        case CPUI_INT_ADD:
            isempty = false;
            mask = in1.mask | in2.mask;
            if (in1.left == in1.right || in2.left == in2.right) {
                step = (in1.step < in2.step) ? in1.step : in2.step; // Smaller step
                left = (in1.left + in2.left) % step;
                right = left;
            } else if (in2.isSingle()) {
                step = in1.step;
                left = (in1.left + in2.left) & mask;
                right = (in1.right + in2.left) & mask;
            } else if (in1.isSingle()) {
                step = in2.step;
                left = (in2.left + in1.left) & mask;
                right = (in2.right + in1.left) & mask;
            } else {
                step = (in1.step < in2.step) ? in1.step : in2.step; // Smaller step
                uintb size1 =
                    (in1.left < in1.right) ? (in1.right - in1.left) : (in1.mask - (in1.left - in1.right) + in1.step);
                left = (in1.left + in2.left) & mask;
                right = (in1.right - in1.step + in2.right - in2.step + step) & mask;
                uintb sizenew = (left < right) ? (right - left) : (mask - (left - right) + step);
                if (sizenew < size1) {
                    right = left; // Over-flow, we covered everything
                }
                normalize();
            }
            break;
        case CPUI_INT_MULT: {
            isempty = false;
            mask = in1.mask | in2.mask;
            uintb constVal;
            if (in1.isSingle()) {
                constVal = in1.getMin();
                step = in2.step;
            } else if (in2.isSingle()) {
                constVal = in2.getMin();
                step = in1.step;
            } else
                return false;
            uint4 tmp = (uint4)constVal;
            while (step < maxStep) {
                if ((tmp & 1) != 0)
                    break;
                step <<= 1;
                tmp >>= 1;
            }
            int4 wholeSize = 8 * sizeof(uintb) - count_leading_zeros(mask);
            if (in1.getMaxInfo() + in2.getMaxInfo() > wholeSize) {
                left = (in1.left * in2.left) % step;
                right = left; // Covered everything
                normalize();
                return true;
            }
            if ((constVal & (mask ^ (mask >> 1))) != 0) { // Multiplying by negative number
                left = ((in1.right - in1.step) * (in2.right - in2.step)) & mask;
                right = ((in1.left * in2.left) + step) & mask;
            } else {
                left = (in1.left * in2.left) & mask;
                right = ((in1.right - in1.step) * (in2.right - in2.step) + step) & mask;
            }
            break;
        }
        case CPUI_INT_LEFT: {
            if (!in2.isSingle())
                return false;
            isempty = false;
            mask = in1.mask;
            step = in1.step;
            uint4 sa = (uint4)in2.getMin();
            uint4 tmp = sa;
            while (step < maxStep && tmp > 0) {
                step <<= 1;
                tmp -= 1;
            }
            left = (in1.left << sa) & mask;
            right = (in1.right << sa) & mask;
            int4 wholeSize = 8 * sizeof(uintb) - count_leading_zeros(mask);
            if (in1.getMaxInfo() + sa > wholeSize) {
                right = left; // Covered everything
                normalize();
                return true;
            }
            break;
        }
        case CPUI_SUBPIECE: {
            if (!in2.isSingle())
                return false;
            isempty = false;
            int4 sa = (int4)in2.left * 8;
            mask = calc_mask(outSize);
            step = (sa == 0) ? in1.step : 1;
            uintb range = (in1.left < in1.right) ? in1.right - in1.left : in1.left - in1.right;

            if (range == 0 || ((range >> sa) > mask)) {
                left = right = 0; // We cover everything
            } else {
                left = in1.left >> sa;
                right = ((in1.right - in1.step) >> sa) + step;
                left &= mask;
                right &= mask;
                normalize();
            }
            break;
        }
        case CPUI_INT_RIGHT: {
            if (!in2.isSingle())
                return false;
            isempty = false;
            int4 sa = (int4)in2.left;
            mask = calc_mask(outSize);
            step = 1; // Lose any step
            if (in1.left < in1.right) {
                left = in1.left >> sa;
                right = ((in1.right - in1.step) >> sa) + 1;
            } else {
                left = 0;
                right = in1.mask >> sa;
            }
            if (left == right) // Don't truncate accidentally to everything
                right = (left + 1) & mask;
            break;
        }
        case CPUI_INT_SRIGHT: {
            if (!in2.isSingle())
                return false;
            isempty = false;
            int4 sa = (int4)in2.left;
            mask = calc_mask(outSize);
            step = 1; // Lose any step
            int4 bitPos = 8 * inSize - 1;
            intb valLeft = sign_extend(in1.left, bitPos);
            intb valRight = sign_extend(in1.right, bitPos);
            if (valLeft >= valRight) {
                valRight = (intb)(mask >> 1); // Max positive
                valLeft = valRight + 1;       // Min negative
                valLeft = sign_extend(valLeft, bitPos);
            }
            left = (valLeft >> sa) & mask;
            right = (((valRight - in1.step) >> sa) + 1) & mask;
            if (left == right) // Don't truncate accidentally to everything
                right = (left + 1) & mask;
            break;
        }
        case CPUI_INT_EQUAL:
        case CPUI_INT_NOTEQUAL:
        case CPUI_INT_SLESS:
        case CPUI_INT_SLESSEQUAL:
        case CPUI_INT_LESS:
        case CPUI_INT_LESSEQUAL:
        case CPUI_INT_CARRY:
        case CPUI_INT_SCARRY:
        case CPUI_INT_SBORROW:
        case CPUI_BOOL_XOR:
        case CPUI_BOOL_AND:
        case CPUI_BOOL_OR:
        case CPUI_FLOAT_EQUAL:
        case CPUI_FLOAT_NOTEQUAL:
        case CPUI_FLOAT_LESS:
        case CPUI_FLOAT_LESSEQUAL:
            // Ops with boolean outcome.  We don't try to eliminate outcomes here.
            isempty = false;
            mask = 0xff;
            step = 1;
            left = 0; // Both true and false are possible
            right = 2;
            break;
        default:
            return false;
    }
    return true;
}

/// \brief Push \b this range forward through a trinary operation
///
/// Push all values in the given ranges through a trinary p-code operator (currenly only CPUI_PTRADD).
/// If the output set of values forms a range, then set \b this to the range and return \b true.
/// \param opc is the given p-code operator
/// \param in1 is the first given input range
/// \param in2 is the second given input range
/// \param in3 is the third given input range
/// \param inSize is the storage space in bytes for the input
/// \param outSize is the storage space in bytes for the output
/// \param maxStep is the maximum to allow step to grow via multiplication
/// \return \b true if the result is known and forms a range
bool CircleRange::pushForwardTrinary(OpCode opc, const CircleRange& in1, const CircleRange& in2, const CircleRange& in3,
                                     int4 inSize, int4 outSize, int4 maxStep) {
    if (opc != CPUI_PTRADD)
        return false;
    CircleRange tmpRange;
    if (!tmpRange.pushForwardBinary(CPUI_INT_MULT, in2, in3, inSize, inSize, maxStep))
        return false;
    return pushForwardBinary(CPUI_INT_ADD, in1, tmpRange, inSize, outSize, maxStep);
}

/// Widen \b this range so at least one of the boundaries matches with the given
/// range, which must contain \b this.
/// \param op2 is the given containing range
/// \param leftIsStable is \b true if we want to match right boundaries
void CircleRange::widen(const CircleRange& op2, bool leftIsStable)

{
    if (leftIsStable) {
        uintb lmod = left % step;
        uintb mod = op2.right % step;
        if (mod <= lmod)
            right = op2.right + (lmod - mod);
        else
            right = op2.right - (mod - lmod);
        right &= mask;
    } else {
        left = op2.left & mask;
    }
    normalize();
}

/// Recover parameters for a comparison PcodeOp, that returns true for
/// input values exactly in \b this range.
/// Return:
///    - 0 on success
///    - 1 if all inputs must return true
///    - 2 if this is not possible
///    - 3 if no inputs must return true
/// \param opc will contain the OpCode for the comparison PcodeOp
/// \param c will contain the constant input to the op
/// \param cslot will indicate the slot holding the constant
/// \return the success code
int4 CircleRange::translate2Op(OpCode& opc, uintb& c, int4& cslot) const

{
    if (isempty)
        return 3;
    if (step != 1)
        return 2;                       // Not possible with a stride
    if (right == ((left + 1) & mask)) { // Single value
        opc = CPUI_INT_EQUAL;
        cslot = 0;
        c = left;
        return 0;
    }
    if (left == ((right + 1) & mask)) { // All but one value
        opc = CPUI_INT_NOTEQUAL;
        cslot = 0;
        c = right;
        return 0;
    }
    if (left == right)
        return 1; // All outputs are possible
    if (left == 0) {
        opc = CPUI_INT_LESS;
        cslot = 1;
        c = right;
        return 0;
    }
    if (right == 0) {
        opc = CPUI_INT_LESS;
        cslot = 0;
        c = (left - 1) & mask;
        return 0;
    }
    if (left == (mask >> 1) + 1) {
        opc = CPUI_INT_SLESS;
        cslot = 1;
        c = right;
        return 0;
    }
    if (right == (mask >> 1) + 1) {
        opc = CPUI_INT_SLESS;
        cslot = 0;
        c = (left - 1) & mask;
        return 0;
    }
    return 2; // Cannot represent
}

/// \param s is the stream to write to
void CircleRange::printRaw(ostream& s) const

{
    if (isempty) {
        s << "(empty)";
        return;
    }
    if (left == right) {
        s << "(full";
        if (step != 1)
            s << ',' << dec << step;
        s << ')';
    } else if (right == ((left + 1) & mask)) {
        s << '[' << hex << left << ']';
    } else {
        s << '[' << hex << left << ',' << right;
        if (step != 1)
            s << ',' << dec << step;
        s << ')';
    }
}

const int4 ValueSet::MAX_STEP = 32;

/// The initial values in \b this are set based on the type of Varnode:
///   - Constant gets the single value
///   - Input gets all possible values
///   - Other Varnodes that are written start with an empty set
///
/// \param v is the given Varnode to attach to
/// \param tCode indicates whether to treat values as constants are relative offsets
void ValueSet::setVarnode(Varnode* v, int4 tCode)

{
    typeCode = tCode;
    vn = v;
    vn->setValueSet(this);
    if (typeCode != 0) {
        opCode = CPUI_MAX;
        numParams = 0;
        range.setRange(0, vn->getSize()); // Treat as offset of 0 relative to special value
        leftIsStable = true;
        rightIsStable = true;
    } else if (vn->isWritten()) {
        PcodeOp* op = vn->getDef();
        opCode = op->code();
        if (opCode == CPUI_INDIRECT) { // Treat CPUI_INDIRECT as CPUI_COPY
            numParams = 1;
            opCode = CPUI_COPY;
        } else
            numParams = op->numInput();
        leftIsStable = false;
        rightIsStable = false;
    } else if (vn->isConstant()) {
        opCode = CPUI_MAX;
        numParams = 0;
        range.setRange(vn->getOffset(), vn->getSize());
        leftIsStable = true;
        rightIsStable = true;
    } else { // Some other form of input
        opCode = CPUI_MAX;
        numParams = 0;
        typeCode = 0;
        range.setFull(vn->getSize());
        leftIsStable = false;
        rightIsStable = false;
    }
}

/// Equations are stored as an array of (slot,range) pairs, ordered on slot.
/// \param slot is the given slot
/// \param type is the constraint characteristic
/// \param constraint is the given range
void ValueSet::addEquation(int4 slot, int4 type, const CircleRange& constraint)

{
    vector<Equation>::iterator iter;
    iter = equations.begin();
    while (iter != equations.end()) {
        if ((*iter).slot > slot)
            break;
        ++iter;
    }
    equations.insert(iter, Equation(slot, type, constraint));
}

/// Examine the input value sets that determine \b this set and decide if it
/// is relative. In general, \b this will be relative if any of its inputs are.
/// Certain combinations are indeterminate, which this method flags by
/// returning \b true. The Varnode attached to \b this must have a defining op.
/// \return \b true if there is an indeterminate combination
bool ValueSet::computeTypeCode(void)

{
    int4 relCount = 0;
    int4 lastTypeCode = 0;
    PcodeOp* op = vn->getDef();
    for (int4 i = 0; i < numParams; ++i) {
        ValueSet* valueSet = op->getIn(i)->getValueSet();
        if (valueSet->typeCode != 0) {
            relCount += 1;
            lastTypeCode = valueSet->typeCode;
        }
    }
    if (relCount == 0) {
        typeCode = 0;
        return false;
    }
    // Only certain operations can propagate a relative value set
    switch (opCode) {
        case CPUI_PTRSUB:
        case CPUI_PTRADD:
        case CPUI_INT_ADD:
        case CPUI_INT_SUB:
            if (relCount == 1)
                typeCode = lastTypeCode;
            else
                return true;
            break;
        case CPUI_CAST:
        case CPUI_COPY:
        case CPUI_INDIRECT:
        case CPUI_MULTIEQUAL:
            typeCode = lastTypeCode;
            break;
        default:
            return true;
    }
    return false;
}

/// Recalculate \b this value set by grabbing the value sets of the inputs to the
/// operator defining the Varnode attached to \b this value set and pushing them
/// forward through the operator.
/// \return \b true if there was a change to \b this value set
bool ValueSet::iterate(Widener& widener)

{
    if (!vn->isWritten())
        return false;
    if (widener.checkFreeze(*this))
        return false;
    if (count == 0) {
        if (computeTypeCode()) {
            setFull();
            return true;
        }
    }
    count += 1; // Count this iteration
    CircleRange res;
    PcodeOp* op = vn->getDef();
    int4 eqPos = 0;
    if (opCode == CPUI_MULTIEQUAL) {
        int4 pieces = 0;
        for (int4 i = 0; i < numParams; ++i) {
            ValueSet* inSet = op->getIn(i)->getValueSet();
            if (doesEquationApply(eqPos, i)) {
                CircleRange rangeCopy(inSet->range);
                if (0 != rangeCopy.intersect(equations[eqPos].range)) {
                    rangeCopy = equations[eqPos].range;
                }
                pieces = res.circleUnion(rangeCopy);
                eqPos += 1; // Equation was used
            } else {
                pieces = res.circleUnion(inSet->range);
            }
            if (pieces == 2) {
                if (res.minimalContainer(inSet->range, MAX_STEP)) // Could not get clean union, force it
                    break;
            }
        }
        if (0 != res.circleUnion(range)) { // Union with the previous iteration's set
            res.minimalContainer(range, MAX_STEP);
        }
        if (!range.isEmpty() && !res.isEmpty()) {
            leftIsStable = range.getMin() == res.getMin();
            rightIsStable = range.getEnd() == res.getEnd();
        }
    } else if (numParams == 1) {
        ValueSet* inSet1 = op->getIn(0)->getValueSet();
        if (doesEquationApply(eqPos, 0)) {
            CircleRange rangeCopy(inSet1->range);
            if (0 != rangeCopy.intersect(equations[eqPos].range)) {
                rangeCopy = equations[eqPos].range;
            }
            if (!res.pushForwardUnary(opCode, rangeCopy, inSet1->vn->getSize(), vn->getSize())) {
                setFull();
                return true;
            }
            eqPos += 1;
        } else if (!res.pushForwardUnary(opCode, inSet1->range, inSet1->vn->getSize(), vn->getSize())) {
            setFull();
            return true;
        }
        leftIsStable = inSet1->leftIsStable;
        rightIsStable = inSet1->rightIsStable;
    } else if (numParams == 2) {
        ValueSet* inSet1 = op->getIn(0)->getValueSet();
        ValueSet* inSet2 = op->getIn(1)->getValueSet();
        if (equations.size() == 0) {
            if (!res.pushForwardBinary(opCode, inSet1->range, inSet2->range, inSet1->vn->getSize(), vn->getSize(),
                                       MAX_STEP)) {
                setFull();
                return true;
            }
        } else {
            CircleRange range1 = inSet1->range;
            CircleRange range2 = inSet2->range;
            if (doesEquationApply(eqPos, 0)) {
                if (0 != range1.intersect(equations[eqPos].range))
                    range1 = equations[eqPos].range;
                eqPos += 1;
            }
            if (doesEquationApply(eqPos, 1)) {
                if (0 != range2.intersect(equations[eqPos].range))
                    range2 = equations[eqPos].range;
            }
            if (!res.pushForwardBinary(opCode, range1, range2, inSet1->vn->getSize(), vn->getSize(), MAX_STEP)) {
                setFull();
                return true;
            }
        }
        leftIsStable = inSet1->leftIsStable && inSet2->leftIsStable;
        rightIsStable = inSet1->rightIsStable && inSet2->rightIsStable;
    } else if (numParams == 3) {
        ValueSet* inSet1 = op->getIn(0)->getValueSet();
        ValueSet* inSet2 = op->getIn(1)->getValueSet();
        ValueSet* inSet3 = op->getIn(2)->getValueSet();
        CircleRange range1 = inSet1->range;
        CircleRange range2 = inSet2->range;
        if (doesEquationApply(eqPos, 0)) {
            if (0 != range1.intersect(equations[eqPos].range))
                range1 = equations[eqPos].range;
            eqPos += 1;
        }
        if (doesEquationApply(eqPos, 1)) {
            if (0 != range2.intersect(equations[eqPos].range))
                range2 = equations[eqPos].range;
        }
        if (!res.pushForwardTrinary(opCode, range1, range2, inSet3->range, inSet1->vn->getSize(), vn->getSize(),
                                    MAX_STEP)) {
            setFull();
            return true;
        }
        leftIsStable = inSet1->leftIsStable && inSet2->leftIsStable;
        rightIsStable = inSet1->rightIsStable && inSet2->rightIsStable;
    } else
        return false; // No way to change this value set

    if (res == range)
        return false;
    if (partHead != (Partition*)0) {
        if (!widener.doWidening(*this, range, res))
            setFull();
    } else
        range = res;
    return true;
}

/// If a landmark was associated with \b this value set, return its range,
/// otherwise return null.
/// \return the landmark range or null
const CircleRange* ValueSet::getLandMark(void) const

{
    // Any equation can serve as a landmark.  We prefer the one restricting the
    // value of an input branch, as these usually give a tighter approximation
    // of the stable point.
    for (int4 i = 0; i < equations.size(); ++i) {
        if (equations[i].typeCode == typeCode)
            return &equations[i].range;
    }
    return (const CircleRange*)0;
}

/// \param s is the stream to print to
void ValueSet::printRaw(ostream& s) const

{
    if (vn == (Varnode*)0)
        s << "root";
    else
        vn->printRaw(s);
    if (typeCode == 0)
        s << " absolute";
    else
        s << " stackptr";
    if (opCode == CPUI_MAX) {
        if (vn->isConstant())
            s << " const";
        else
            s << " input";
    } else
        s << ' ' << get_opname(opCode);
    s << ' ';
    range.printRaw(s);
}

/// \param o is the PcodeOp reading the value set
/// \param slt is the input slot the values are coming in from
void ValueSetRead::setPcodeOp(PcodeOp* o, int4 slt)

{
    typeCode = 0;
    op = o;
    slot = slt;
    equationTypeCode = -1;
}

/// \param slt is the given slot
/// \param type is the constraint characteristic
/// \param constraint is the given range
void ValueSetRead::addEquation(int4 slt, int4 type, const CircleRange& constraint)

{
    if (slot == slt) {
        equationTypeCode = type;
        equationConstraint = constraint;
    }
}

/// This value set will be the same as the ValueSet of the Varnode being read but may
/// be modified due to additional control-flow constraints
void ValueSetRead::compute(void)

{
    Varnode* vn = op->getIn(slot);
    ValueSet* valueSet = vn->getValueSet();
    typeCode = valueSet->getTypeCode();
    range = valueSet->getRange();
    leftIsStable = valueSet->isLeftStable();
    rightIsStable = valueSet->isRightStable();
    if (typeCode == equationTypeCode) {
        if (0 != range.intersect(equationConstraint)) {
            range = equationConstraint;
        }
    }
}

/// \param s is the stream to print to
void ValueSetRead::printRaw(ostream& s) const

{
    s << "Read: " << get_opname(op->code());
    s << '(' << op->getSeqNum() << ')';
    if (typeCode == 0)
        s << " absolute ";
    else
        s << " stackptr ";
    range.printRaw(s);
}

int4 WidenerFull::determineIterationReset(const ValueSet& valueSet)

{
    if (valueSet.getCount() >= widenIteration)
        return widenIteration; // Reset to point just after any widening
    return 0;                  // Delay widening, if we haven't performed it yet
}

bool WidenerFull::checkFreeze(const ValueSet& valueSet)

{
    return valueSet.getRange().isFull();
}

bool WidenerFull::doWidening(const ValueSet& valueSet, CircleRange& range, const CircleRange& newRange)

{
    if (valueSet.getCount() < widenIteration) {
        range = newRange;
        return true;
    } else if (valueSet.getCount() == widenIteration) {
        const CircleRange* landmark = valueSet.getLandMark();
        if (landmark != (const CircleRange*)0) {
            bool leftIsStable = range.getMin() == newRange.getMin();
            range = newRange; // Preserve any new step information
            if (landmark->contains(range)) {
                range.widen(*landmark, leftIsStable);
                return true;
            } else {
                CircleRange constraint = *landmark;
                constraint.invert();
                if (constraint.contains(range)) {
                    range.widen(constraint, leftIsStable);
                    return true;
                }
            }
        }
    } else if (valueSet.getCount() < fullIteration) {
        range = newRange;
        return true;
    }
    return false; // Indicate that constrained widening failed (set to full)
}

int4 WidenerNone::determineIterationReset(const ValueSet& valueSet)

{
    if (valueSet.getCount() >= freezeIteration)
        return freezeIteration; // Reset to point just after any widening
    return valueSet.getCount();
}

bool WidenerNone::checkFreeze(const ValueSet& valueSet)

{
    if (valueSet.getRange().isFull())
        return true;
    return (valueSet.getCount() >= freezeIteration);
}

bool WidenerNone::doWidening(const ValueSet& valueSet, CircleRange& range, const CircleRange& newRange)

{
    range = newRange;
    return true;
}

/// \brief Construct an iterator over the outbound edges of the given ValueSet node
///
/// Mostly this just forwards the ValueSets attached to output Varnodes
/// of the descendant ops of the Varnode attached to the given node, but this
/// allows for an artificial root node so we can simulate multiple input nodes.
/// \param node is the given ValueSet node (NULL if this is the simulated root)
/// \param roots is the list of input ValueSets to use for the simulated root
ValueSetSolver::ValueSetEdge::ValueSetEdge(ValueSet* node, const vector<ValueSet*>& roots)

{
    vn = node->getVarnode();
    if (vn == (Varnode*)0) { // Assume this is the simulated root
        rootEdges = &roots;  // Set up for simulated edges
        rootPos = 0;
    } else {
        rootEdges = (const vector<ValueSet*>*)0;
        iter = vn->beginDescend();
    }
}

/// \brief Get the ValueSet pointed to by this iterator and advance the iterator
///
/// This method assumes all Varnodes with an attached ValueSet have been marked.
/// \return the next ValueSet or NULL if the end of the list is reached
ValueSet* ValueSetSolver::ValueSetEdge::getNext(void)

{
    if (vn == (Varnode*)0) {
        if (rootPos < rootEdges->size()) {
            ValueSet* res = (*rootEdges)[rootPos];
            rootPos += 1;
            return res;
        }
        return (ValueSet*)0;
    }
    while (iter != vn->endDescend()) {
        PcodeOp* op = *iter;
        ++iter;
        Varnode* outVn = op->getOut();
        if (outVn != (Varnode*)0 && outVn->isMark()) {
            return outVn->getValueSet();
        }
    }
    return (ValueSet*)0;
}

} // namespace ghidra
