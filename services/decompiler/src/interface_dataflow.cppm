// Native decompiler dataflow interface declarations and implementations.
export module recode.decompiler:dataflow;
import std;
import :foundation;
import :serialization;
import :address;
import :pcode;
import :memory;
import :datatypes;
import :rendering;

export namespace ghidra {
/// Forward declaration used by operation signatures before the Varnode definition.
class Varnode;

// Converted declaration source: typeop_interface.cppm

class PcodeOp;
class Translate;

/// \brief Associate data-type and behavior information with a specific p-code op-code.
///
/// This holds all information about a p-code op-code. The main PcodeOp object holds this
/// as a representative of the op-code.  The evaluate* methods can be used to let the op-code
/// act on constant input values. The getOutput* and getInput* methods are used to obtain
/// data-type information that is specific to the op-code. This also holds other PcodeOp
/// boolean properties that are set in common for the op-code.
class TypeOp {
public:
    enum {
        inherits_sign = 1,      ///< Operator token inherits signedness from its inputs
        inherits_sign_zero = 2, ///< Only inherits sign from first operand, not the second
        shift_op = 4,           ///< Shift operation
        arithmetic_op = 8,      ///< Operation involving addition, multiplication, or division
        logical_op = 0x10,      ///< Logical operation
        floatingpoint_op = 0x20 ///< Floating-point operation
    };

protected:
    TypeFactory* tlst;  ///< Pointer to data-type factory
    OpCode opcode;      ///< The op-code value
    uint4 opflags;      ///< Cached pcode-op properties for this op-code
    uint4 addlflags;    ///< Additional properties
    string name;        ///< Symbol denoting this operation
    OpBehavior* behave; ///< Object for emulating the behavior of the op-code

    /// \brief Set the data-type (as a meta-type) associated with inputs to this opcode
    ///
    /// \param val is the data-type of inputs
    virtual void setMetatypeIn(type_metatype val) {}

    /// \brief Set the data-type (as a meta-type) associated with outputs of this opcode
    ///
    /// \param val is the data-type of outputs
    virtual void setMetatypeOut(type_metatype val) {}
    virtual void setSymbol(const string& nm) {
        name = nm;
    } ///< Set the display symbol associated with the op-code
public:
    TypeOp(TypeFactory* t, OpCode opc, const string& n); ///< Constructor
    virtual ~TypeOp(void);                               ///< Destructor
    const string& getName(void) const {
        return name;
    } ///< Get the display name of the op-code
    OpCode getOpcode(void) const {
        return opcode;
    } ///< Get the op-code value
    uint4 getFlags(void) const {
        return opflags;
    } ///< Get the properties associated with the op-code
    OpBehavior* getBehavior(void) const {
        return behave;
    } ///< Get the behavior associated with the op-code

    /// \brief Emulate the unary op-code on an input value
    ///
    /// \param sizeout is the size of the output in bytes
    /// \param sizein is the size of the input in bytes
    /// \param in1 is the input value
    /// \return the output value
    uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
        return behave->evaluateUnary(sizeout, sizein, in1);
    }

    /// \brief Emulate the binary op-code on an input value
    ///
    /// \param sizeout is the size of the output in bytes
    /// \param sizein is the size of the inputs in bytes
    /// \param in1 is the first input value
    /// \param in2 is the second input value
    /// \return the output value
    uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
        return behave->evaluateBinary(sizeout, sizein, in1, in2);
    }

    /// \brief Emulate the ternary op-code on an input value
    ///
    /// \param sizeout is the size of the output in bytes
    /// \param sizein is the size of the inputs in bytes
    /// \param in1 is the first input value
    /// \param in2 is the second input value
    /// \param in3 is the third input value
    /// \return the output value
    uintb evaluateTernary(int4 sizeout, int4 sizein, uintb in1, uintb in2, uintb in3) const {
        return behave->evaluateTernary(sizeout, sizein, in1, in2, in3);
    }

    /// \brief Reverse the binary op-code operation, recovering a constant input value
    ///
    /// If the output value and one of the input values is known, recover the value
    /// of the other input.
    /// \param slot is the input slot to recover
    /// \param sizeout is the size of the output in bytes
    /// \param out is the output value
    /// \param sizein is the size of the inputs in bytes
    /// \param in is the known input value
    /// \return the input value corresponding to the \b slot
    uintb recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const {
        return behave->recoverInputBinary(slot, sizeout, out, sizein, in);
    }

    /// \brief Reverse the unary op-code operation, recovering a constant input value
    ///
    /// If the output value is known, recover the input value.
    /// \param sizeout is the size of the output in bytes
    /// \param out is the output value
    /// \param sizein is the size of the input in bytes
    /// \return the input value
    uintb recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const {
        return behave->recoverInputUnary(sizeout, out, sizein);
    }

    bool isCommutative(void) const; ///< Return \b true if this op-code is commutative

    /// \brief Return \b true if the op-code inherits its signedness from its inputs
    bool inheritsSign(void) const {
        return ((addlflags & inherits_sign) != 0);
    }

    /// \brief Return \b true if the op-code inherits its signedness from only its first input
    bool inheritsSignFirstParamOnly(void) const {
        return ((addlflags & inherits_sign_zero) != 0);
    }

    /// \brief Return \b true if the op-code is a shift (INT_LEFT, INT_RIGHT, or INT_SRIGHT)
    bool isShiftOp(void) const {
        return ((addlflags & shift_op) != 0);
    }

    /// \brief Return \b true if the opcode is INT_ADD, INT_MULT, INT_DIV, INT_REM, or other arithmetic op
    bool isArithmeticOp(void) const {
        return ((addlflags & arithmetic_op) != 0);
    }

    /// \brief Return \b true if the opcode is INT_AND, INT_OR, INT_XOR, or other logical op
    bool isLogicalOp(void) const {
        return ((addlflags & logical_op) != 0);
    }

    /// \brief Return \b true if the opcode is FLOAT_ADD, FLOAT_MULT, or other floating-point operation
    bool isFloatingPointOp(void) const {
        return ((addlflags & floatingpoint_op) != 0);
    }

    /// \brief Find the minimal (or suggested) data-type of an output to \b this op-code
    virtual Datatype* getOutputLocal(const PcodeOp* op) const;

    /// \brief Find the minimal (or suggested) data-type of an input to \b this op-code
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;

    /// \brief Find the data-type of the output that would be assigned by a compiler
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;

    /// \brief Find the data-type of the input to a specific PcodeOp
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;

    /// \brief Propagate an incoming data-type across a specific PcodeOp
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);

    /// \brief Push the specific PcodeOp to the emitter's RPN stack
    ///
    /// Given a specific language and PcodeOp, emit the expression rooted at the operation.
    /// \param lng is the PrintLanguage to emit
    /// \param op is the specific PcodeOp
    /// \param readOp is the PcodeOp consuming the output (or null)
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const = 0;

    /// \brief Print (for debugging purposes) \b this specific PcodeOp to the stream
    ///
    /// \param s is the output stream
    /// \param op is the specific PcodeOp to print
    virtual void printRaw(ostream& s, const PcodeOp* op) = 0;

    /// \brief Get the name of the op-code as it should be displayed in context.
    ///
    /// Depending on the context, the same op-code may get displayed in different ways.
    /// \param op is the PcodeOp context
    /// \return the display token
    virtual string getOperatorName(const PcodeOp* op) const {
        return name;
    }

    /// \brief Build a map from op-code value to the TypeOp information objects
    static void registerInstructions(vector<TypeOp*>& inst, TypeFactory* tlst, const Translate* trans);

    /// \brief Toggle Java specific aspects of the op-code information
    static void selectJavaOperators(vector<TypeOp*>& inst, bool val);

    /// \brief Return the floating-point operation associated with the \e sign bit manipulation by the given PcodeOp
    static OpCode floatSignManipulation(PcodeOp* op);
    static Datatype* propagateToPointer(TypeFactory* t, Datatype* dt, int4 sz, int4 wordsz);
    static Datatype* propagateFromPointer(TypeFactory* t, Datatype* dt, int4 sz);
};

// Major classes of operations

/// \brief A generic binary operator: two inputs and one output
///
/// All binary op-codes have a single data-type for input values
/// and a data-type for the output value
class TypeOpBinary : public TypeOp {
    type_metatype metaout; ///< The metatype of the output
    type_metatype metain;  ///< The metatype of the inputs
    virtual void setMetatypeIn(type_metatype val) {
        metain = val;
    }
    virtual void setMetatypeOut(type_metatype val) {
        metaout = val;
    }

public:
    TypeOpBinary(TypeFactory* t, OpCode opc, const string& n, type_metatype mout, type_metatype min)
        : TypeOp(t, opc, n) {
        metaout = mout;
        metain = min;
    } ///< Constructor
    virtual Datatype* getOutputLocal(const PcodeOp* op) const;
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief A generic unary operator: one input and one output
///
/// All unary op-codes have data-type for the input value and a
/// data-type for the output value
class TypeOpUnary : public TypeOp {
    type_metatype metaout; ///< The metatype of the output
    type_metatype metain;  ///< The metatype of the input
    virtual void setMetatypeIn(type_metatype val) {
        metain = val;
    }
    virtual void setMetatypeOut(type_metatype val) {
        metaout = val;
    }

public:
    TypeOpUnary(TypeFactory* t, OpCode opc, const string& n, type_metatype mout, type_metatype min)
        : TypeOp(t, opc, n) {
        metaout = mout;
        metain = min;
    } ///< Constructor
    virtual Datatype* getOutputLocal(const PcodeOp* op) const;
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief A generic functional operator.
///
/// The operator takes one or more inputs (with the same data-type by default)
/// and produces one output with  specific data-type
class TypeOpFunc : public TypeOp {
    type_metatype metaout; ///< The metatype of the output
    type_metatype metain;  ///< The metatype of the inputs
    virtual void setMetatypeIn(type_metatype val) {
        metain = val;
    }
    virtual void setMetatypeOut(type_metatype val) {
        metaout = val;
    }

public:
    TypeOpFunc(TypeFactory* t, OpCode opc, const string& n, type_metatype mout, type_metatype min) : TypeOp(t, opc, n) {
        metaout = mout;
        metain = min;
    } ///< Constructor
    virtual Datatype* getOutputLocal(const PcodeOp* op) const;
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

// A class for each op-code

/// \brief Information about the COPY op-code
class TypeOpCopy : public TypeOp {
public:
    TypeOpCopy(TypeFactory* t); ///< Constructor
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opCopy(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the LOAD op-code
class TypeOpLoad : public TypeOp {
public:
    TypeOpLoad(TypeFactory* t); ///< Constructor
    //  virtual Datatype *getInputLocal(const PcodeOp *op,int4 slot) const;
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opLoad(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the STORE op-code
class TypeOpStore : public TypeOp {
public:
    TypeOpStore(TypeFactory* t); ///< Constructor
    //  virtual Datatype *getInputLocal(const PcodeOp *op,int4 slot) const;
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opStore(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the BRANCH op-code
class TypeOpBranch : public TypeOp {
public:
    TypeOpBranch(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opBranch(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the CBRANCH op-code
class TypeOpCbranch : public TypeOp {
public:
    TypeOpCbranch(TypeFactory* t); ///< Constructor
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opCbranch(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the BRANCHIND op-code
class TypeOpBranchind : public TypeOp {
public:
    TypeOpBranchind(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opBranchind(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the CALL op-code
class TypeOpCall : public TypeOp {
public:
    TypeOpCall(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opCall(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* getOutputLocal(const PcodeOp* op) const;
};

/// \brief Information about the CALLIND op-code
class TypeOpCallind : public TypeOp {
public:
    TypeOpCallind(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opCallind(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* getOutputLocal(const PcodeOp* op) const;
};

/// \brief Information about the CALLOTHER op-code (user defined p-code operations)
class TypeOpCallother : public TypeOp {
public:
    TypeOpCallother(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opCallother(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual string getOperatorName(const PcodeOp* op) const;
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* getOutputLocal(const PcodeOp* op) const;
};

/// \brief Information about the RETURN op-code
class TypeOpReturn : public TypeOp {
public:
    TypeOpReturn(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opReturn(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
};

/// \brief Information about the INT_EQUAL op-code
class TypeOpEqual : public TypeOpBinary {
public:
    TypeOpEqual(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntEqual(op);
    }
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    static Datatype* propagateAcrossCompare(Datatype* alttype, TypeFactory* typegrp, Varnode* invn, Varnode* outvn,
                                            int4 inslot, int4 outslot);
};

/// \brief Information about the INT_NOTEQUAL op-code
class TypeOpNotEqual : public TypeOpBinary {
public:
    TypeOpNotEqual(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntNotEqual(op);
    }
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
};

/// \brief Information about the INT_SLESS op-code
class TypeOpIntSless : public TypeOpBinary {
public:
    TypeOpIntSless(TypeFactory* t); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntSless(op);
    }
};

/// \brief Information about the INT_SLESSEQUAL op-code
class TypeOpIntSlessEqual : public TypeOpBinary {
public:
    TypeOpIntSlessEqual(TypeFactory* t); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntSlessEqual(op);
    }
};

/// \brief Information about the INT_LESS op-code
class TypeOpIntLess : public TypeOpBinary {
public:
    TypeOpIntLess(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntLess(op);
    }
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
};

/// \brief Information about the INT_LESSEQUAL op-code
class TypeOpIntLessEqual : public TypeOpBinary {
public:
    TypeOpIntLessEqual(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntLessEqual(op);
    }
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
};

/// \brief Information about the INT_ZEXT op-code
class TypeOpIntZext : public TypeOpFunc {
public:
    TypeOpIntZext(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntZext(op, readOp);
    }
    virtual string getOperatorName(const PcodeOp* op) const;
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_SEXT op-code
class TypeOpIntSext : public TypeOpFunc {
public:
    TypeOpIntSext(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntSext(op, readOp);
    }
    virtual string getOperatorName(const PcodeOp* op) const;
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_ADD op-code
class TypeOpIntAdd : public TypeOpBinary {
public:
    TypeOpIntAdd(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntAdd(op);
    }
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    static Datatype* propagateAddIn2Out(Datatype* alttype, TypeFactory* typegrp, PcodeOp* op, int4 inslot);
    static int4 propagateAddPointer(uintb& off, PcodeOp* op, int4 slot, int4 sz);
};

/// \brief Information about the INT_SUB op-code
class TypeOpIntSub : public TypeOpBinary {
public:
    TypeOpIntSub(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntSub(op);
    }
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_CARRY op-code
class TypeOpIntCarry : public TypeOpFunc {
public:
    TypeOpIntCarry(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntCarry(op);
    }
    virtual string getOperatorName(const PcodeOp* op) const;
};

/// \brief Information about the INT_SCARRY op-code
class TypeOpIntScarry : public TypeOpFunc {
public:
    TypeOpIntScarry(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntScarry(op);
    }
    virtual string getOperatorName(const PcodeOp* op) const;
};

/// \brief Information about the INT_SBORROW op-code
class TypeOpIntSborrow : public TypeOpFunc {
public:
    TypeOpIntSborrow(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntSborrow(op);
    }
    virtual string getOperatorName(const PcodeOp* op) const;
};

/// \brief Information about the INT_2COMP op-code
class TypeOpInt2Comp : public TypeOpUnary {
public:
    TypeOpInt2Comp(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opInt2Comp(op);
    }
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_NEGATE op-code
class TypeOpIntNegate : public TypeOpUnary {
public:
    TypeOpIntNegate(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntNegate(op);
    }
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_XOR op-code
class TypeOpIntXor : public TypeOpBinary {
public:
    TypeOpIntXor(TypeFactory* t); ///< Constructor
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntXor(op);
    }
};

/// \brief Information about the INT_AND op-code
class TypeOpIntAnd : public TypeOpBinary {
public:
    TypeOpIntAnd(TypeFactory* t); ///< Constructor
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntAnd(op);
    }
};

/// \brief Information about the INT_OR op-code
class TypeOpIntOr : public TypeOpBinary {
public:
    TypeOpIntOr(TypeFactory* t); ///< Constructor
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntOr(op);
    }
};

/// \brief Information about the INT_LEFT op-code
class TypeOpIntLeft : public TypeOpBinary {
public:
    TypeOpIntLeft(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntLeft(op);
    }
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_RIGHT op-code
class TypeOpIntRight : public TypeOpBinary {
public:
    TypeOpIntRight(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntRight(op);
    }
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_SRIGHT op-code
class TypeOpIntSright : public TypeOpBinary {
public:
    TypeOpIntSright(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntSright(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_MULT op-code
class TypeOpIntMult : public TypeOpBinary {
public:
    TypeOpIntMult(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntMult(op);
    }
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_DIV op-code
class TypeOpIntDiv : public TypeOpBinary {
public:
    TypeOpIntDiv(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntDiv(op);
    }
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_SDIV op-code
class TypeOpIntSdiv : public TypeOpBinary {
public:
    TypeOpIntSdiv(TypeFactory* t); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntSdiv(op);
    }
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_REM op-code
class TypeOpIntRem : public TypeOpBinary {
public:
    TypeOpIntRem(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntRem(op);
    }
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
};

/// \brief Information about the INT_SREM op-code
class TypeOpIntSrem : public TypeOpBinary {
public:
    TypeOpIntSrem(TypeFactory* t); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIntSrem(op);
    }
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
};

/// \brief Information about the BOOL_NEGATE op-code
class TypeOpBoolNegate : public TypeOpUnary {
public:
    TypeOpBoolNegate(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opBoolNegate(op);
    }
};

/// \brief Information about the BOOL_XOR op-code
class TypeOpBoolXor : public TypeOpBinary {
public:
    TypeOpBoolXor(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opBoolXor(op);
    }
};

/// \brief Information about the BOOL_AND op-code
class TypeOpBoolAnd : public TypeOpBinary {
public:
    TypeOpBoolAnd(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opBoolAnd(op);
    }
};

/// \brief Information about the BOOL_OR op-code
class TypeOpBoolOr : public TypeOpBinary {
public:
    TypeOpBoolOr(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opBoolOr(op);
    }
};

/// \brief Information about the FLOAT_EQUAL op-code
class TypeOpFloatEqual : public TypeOpBinary {
public:
    TypeOpFloatEqual(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatEqual(op);
    }
};

/// \brief Information about the FLOAT_NOTEQUAL op-code
class TypeOpFloatNotEqual : public TypeOpBinary {
public:
    TypeOpFloatNotEqual(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatNotEqual(op);
    }
};

/// \brief Information about the FLOAT_LESS op-code
class TypeOpFloatLess : public TypeOpBinary {
public:
    TypeOpFloatLess(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatLess(op);
    }
};

/// \brief Information about the FLOAT_LESSEQUAL op-code
class TypeOpFloatLessEqual : public TypeOpBinary {
public:
    TypeOpFloatLessEqual(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatLessEqual(op);
    }
};

/// \brief Information about the FLOAT_NAN op-code
class TypeOpFloatNan : public TypeOpFunc {
public:
    TypeOpFloatNan(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatNan(op);
    }
};

/// \brief Information about the FLOAT_ADD op-code
class TypeOpFloatAdd : public TypeOpBinary {
public:
    TypeOpFloatAdd(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatAdd(op);
    }
};

/// \brief Information about the FLOAT_DIV op-code
class TypeOpFloatDiv : public TypeOpBinary {
public:
    TypeOpFloatDiv(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatDiv(op);
    }
};

/// \brief Information about the FLOAT_MULT op-code
class TypeOpFloatMult : public TypeOpBinary {
public:
    TypeOpFloatMult(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatMult(op);
    }
};

/// \brief Information about the FLOAT_SUB op-code
class TypeOpFloatSub : public TypeOpBinary {
public:
    TypeOpFloatSub(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatSub(op);
    }
};

/// \brief Information about the FLOAT_NEG op-code
class TypeOpFloatNeg : public TypeOpUnary {
public:
    TypeOpFloatNeg(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void printRaw(ostream& s, const PcodeOp* op);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatNeg(op);
    }
};

/// \brief Information about the FLOAT_ABS op-code
class TypeOpFloatAbs : public TypeOpFunc {
public:
    TypeOpFloatAbs(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatAbs(op);
    }
};

/// \brief Information about the FLOAT_SQRT op-code
class TypeOpFloatSqrt : public TypeOpFunc {
public:
    TypeOpFloatSqrt(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatSqrt(op);
    }
};

/// \brief Information about the FLOAT_INT2FLOAT op-code
class TypeOpFloatInt2Float : public TypeOpFunc {
public:
    TypeOpFloatInt2Float(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatInt2Float(op);
    }
    static const PcodeOp* absorbZext(const PcodeOp* op);
    static int4 preferredZextSize(int4 inSize);
};

/// \brief Information about the FLOAT_FLOAT2FLOAT op-code
class TypeOpFloatFloat2Float : public TypeOpFunc {
public:
    TypeOpFloatFloat2Float(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatFloat2Float(op);
    }
};

/// \brief Information about the FLOAT_TRUNC op-code
class TypeOpFloatTrunc : public TypeOpFunc {
public:
    TypeOpFloatTrunc(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatTrunc(op);
    }
};

/// \brief Information about the FLOAT_CEIL op-code
class TypeOpFloatCeil : public TypeOpFunc {
public:
    TypeOpFloatCeil(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatCeil(op);
    }
};

/// \brief Information about the FLOAT_FLOOR op-code
class TypeOpFloatFloor : public TypeOpFunc {
public:
    TypeOpFloatFloor(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatFloor(op);
    }
};

/// \brief Information about the FLOAT_ROUND op-code
class TypeOpFloatRound : public TypeOpFunc {
public:
    TypeOpFloatRound(TypeFactory* t, const Translate* trans); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opFloatRound(op);
    }
};

/// \brief Information about the MULTIEQUAL op-code
class TypeOpMulti : public TypeOp {
public:
    TypeOpMulti(TypeFactory* t); ///< Constructor
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opMultiequal(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the INDIRECT op-code
class TypeOpIndirect : public TypeOp {
public:
    TypeOpIndirect(TypeFactory* t); ///< Constructor
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opIndirect(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the PIECE op-code
class TypeOpPiece : public TypeOpFunc {
    int4 nearPointerSize; ///< Size of near (truncated) pointer (if not 0)
    int4 farPointerSize;  ///< Size of far (extended) pointer (if not 0)
public:
    TypeOpPiece(TypeFactory* t); ///< Constructor
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual string getOperatorName(const PcodeOp* op) const;
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opPiece(op);
    }
    static int4 computeByteOffsetForComposite(const PcodeOp* op, int4 slot);
};

/// \brief Information about the SUBPIECE op-code
class TypeOpSubpiece : public TypeOpFunc {
    int4 nearPointerSize; ///< Size of near (truncated) pointer (if not 0)
    int4 farPointerSize;  ///< Size of far (extended) pointer (if not 0)
public:
    TypeOpSubpiece(TypeFactory* t); ///< Constructor
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual string getOperatorName(const PcodeOp* op) const;
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opSubpiece(op);
    }
    static int4 computeByteOffsetForComposite(const PcodeOp* op);
};

/// \brief Information about the CAST op-code
class TypeOpCast : public TypeOp {
public:
    TypeOpCast(TypeFactory* t); ///< Constructor
                                // We don't care what types are cast
                                // So no input and output requirements
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opCast(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the PTRADD op-code
class TypeOpPtradd : public TypeOp {
public:
    TypeOpPtradd(TypeFactory* t); ///< Constructor
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* getOutputLocal(const PcodeOp* op) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opPtradd(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the PTRSUB op-code
class TypeOpPtrsub : public TypeOp {
public:
    TypeOpPtrsub(TypeFactory* t); ///< Constructor
    virtual Datatype* getOutputLocal(const PcodeOp* op) const;
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opPtrsub(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the SEGMENTOP op-code
///
/// The segment operator is a placeholder for address mappings
/// (i.e. from virtual to physical) that a compiler (or processor)
/// may generate as part of its memory model. Typically this is
/// of little concern to the high-level code, so this scheme allows
/// the decompiler to track it but ignore it where appropriate,
/// such as in type propagation and printing high-level expressions
class TypeOpSegment : public TypeOp {
public:
    TypeOpSegment(TypeFactory* t); ///< Constructor
    //  virtual Datatype *getOutputLocal(const PcodeOp *op) const;
    //  virtual Datatype *getInputLocal(const PcodeOp *op,int4 slot) const;
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opSegmentOp(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the CPOOLREF op-code
class TypeOpCpoolref : public TypeOp {
    ConstantPool* cpool; ///< The constant pool container
public:
    TypeOpCpoolref(TypeFactory* t); ///< Constructor
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const {
        return (Datatype*)0;
    } // Never needs casting
    virtual Datatype* getOutputLocal(const PcodeOp* op) const;
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opCpoolRefOp(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the NEW op-code
class TypeOpNew : public TypeOp {
public:
    TypeOpNew(TypeFactory* t); ///< Constructor
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const {
        return (Datatype*)0;
    } // Never needs casting
    virtual Datatype* propagateType(Datatype* alttype, PcodeOp* op, Varnode* invn, Varnode* outvn, int4 inslot,
                                    int4 outslot);
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opNewOp(op);
    }
    virtual void printRaw(ostream& s, const PcodeOp* op);
};

/// \brief Information about the INSERT op-code
class TypeOpInsert : public TypeOpFunc {
public:
    TypeOpInsert(TypeFactory* t); ///< Constructor
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opInsertOp(op);
    }
};

/// \brief Information about the ZPULL op-code
class TypeOpZpull : public TypeOpFunc {
public:
    TypeOpZpull(TypeFactory* t); ///< Constructor
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opZpullOp(op);
    }
};

/// \brief Information about the SPULL op-code
class TypeOpSpull : public TypeOpFunc {
public:
    TypeOpSpull(TypeFactory* t); ///< Constructor
    virtual Datatype* getInputLocal(const PcodeOp* op, int4 slot) const;
    virtual Datatype* getInputCast(const PcodeOp* op, int4 slot, const CastStrategy* castStrategy) const;
    virtual Datatype* getOutputToken(const PcodeOp* op, CastStrategy* castStrategy) const;
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opSpullOp(op);
    }
};

/// \brief Information about the POPCOUNT op-code
class TypeOpPopcount : public TypeOpFunc {
public:
    TypeOpPopcount(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opPopcountOp(op);
    }
};

/// \brief Information about the LZCOUNT op-code
class TypeOpLzcount : public TypeOpFunc {
public:
    TypeOpLzcount(TypeFactory* t); ///< Constructor
    virtual void push(PrintLanguage* lng, const PcodeOp* op, const PcodeOp* readOp) const {
        lng->opLzcountOp(op);
    }
};

// Converted declaration source: op_interface.cppm

extern ElementId ELEM_IOP;    ///< Marshaling element \<iop>
extern ElementId ELEM_UNIMPL; ///< Marshaling element \<unimpl>

/// \brief Space for storing internal PcodeOp pointers as addresses
///
/// It is convenient and efficient to replace the formally encoded
/// branch target addresses with a pointer to the actual PcodeOp
/// being branched to.  This special \b iop space allows a PcodeOp
/// pointer to be encoded as an address so it can be stored as
/// part of an input varnode, in place of the target address, in
/// a \e branching operation.  The pointer is encoded as an offset
/// within the \b fspec space.
class IopSpace : public AddrSpace {
public:
    IopSpace(AddrSpaceManager* m, const Translate* t, int4 ind);
    virtual void encodeAttributes(Encoder& encoder, uintb offset) const {
        encoder.writeString(ATTRIB_SPACE, "iop");
    }
    virtual void encodeAttributes(Encoder& encoder, uintb offset, int4 size) const {
        encoder.writeString(ATTRIB_SPACE, "iop");
    }
    virtual void printRaw(ostream& s, uintb offset) const;
    virtual void decode(Decoder& decoder);
    static const string NAME; ///< Reserved name for the iop space
};

/// \brief Lowest level operation of the \b p-code language
///
/// The philosophy here is to have only one version of any type of operation,
/// and to be completely explicit about all effects.
/// All operations except the control flow operations have exactly one
/// explicit output. Any given operation can have multiple inputs, but all
/// are listed explicitly.
///
/// Input and output size for an operation are specified explicitly. All
/// inputs must be of the same size.
/// Except for the above restrictions, input and output can be any size
/// in bytes.
///
/// P-code can be either big or little endian, this is determined
/// by the language being translated from

class PcodeOp {
    friend class BlockBasic; // Just insert_before, insert_after, setOrder
    friend class Funcdata;
    friend class CloneBlockOps;
    friend class PcodeOpBank;
    friend class VarnodeBank; // Only uses setInput
public:
    /// Boolean attributes (flags) that can be placed on a PcodeOp. Even though this enum is public, these are
    /// all set and read internally, although many are read publicly via \e get or \e is methods.
    enum {
        startbasic = 1,          ///< This instruction starts a basic block
        branch = 2,              ///< This instruction is a branch
        call = 4,                ///< This instruction calls a subroutine
        returns = 0x8,           ///< This instruction returns to caller
        nocollapse = 0x10,       ///< This op cannot be collapsed further
        dead = 0x20,             ///< This operation is dead
        marker = 0x40,           ///< special placeholder op (multiequal or indirect)
                                 ///< or CPUI_COPY between different copies
                                 ///< of same variable
        booloutput = 0x80,       ///< Boolean operation
        boolean_flip = 0x100,    ///< Set if condition must be false to take branch
        fallthru_true = 0x200,   ///< Set if fallthru happens on true condition
        indirect_source = 0x400, ///< Op is source of (one or more) CPUI_INDIRECTs
        coderef = 0x800,         ///< The first parameter to this op is a coderef
        startmark = 0x1000,      ///< This op is the first in its instruction
        mark = 0x2000,           ///< Used by many algorithms that need to detect loops or avoid repeats
        commutative = 0x4000,    ///< Order of input parameters does not matter
        unary = 0x8000,          ///< Evaluate as unary expression
        binary = 0x10000,        ///< Evaluate as binary expression
        special = 0x20000,       ///< Cannot be evaluated (without special processing)
        ternary = 0x40000,       ///< Evaluate as ternary operator (or higher)
        return_copy = 0x80000,  ///< Special form of COPY op for holding global values to (past) the end of the function
        nonprinting = 0x100000, ///< Op should not be directly printed as source
        halt = 0x200000,        ///< instruction causes processor or process to halt
        badinstruction = 0x400000,     ///< placeholder for bad instruction data
        unimplemented = 0x800000,      ///< placeholder for unimplemented instruction
        noreturn = 0x1000000,          ///< placeholder for previous call that doesn't exit
        missing = 0x2000000,           ///< ops at this address were not generated
        spacebase_ptr = 0x4000000,     ///< Loads or stores from a dynamic pointer into a spacebase
        indirect_creation = 0x8000000, ///< Output varnode is created by indirect effect
        calculated_bool = 0x10000000,  ///< Output has been determined to be a 1-bit boolean value
        has_callspec = 0x20000000,     ///< Op has a call specification associated with it
        ptrflow = 0x40000000,          ///< Op consumes or produces a ptr
        indirect_store = 0x80000000    ///< CPUI_INDIRECT is caused by CPUI_STORE
    };
    enum {
        special_prop = 1,             ///< Does some special form of datatype propagation
        special_print = 2,            ///< Op is marked for special printing
        modified = 4,                 ///< This op has been modified by the current action
        warning = 8,                  ///< Warning has been generated for this op
        incidental_copy = 0x10,       ///< Treat this as \e incidental for parameter recovery algorithms
        is_cpool_transformed = 0x20,  ///< Have we checked for cpool transforms
        stop_type_propagation = 0x40, ///< Stop data-type propagation into output from descendants
        hold_output = 0x80,           ///< Output varnode (of call) should not be removed if it is unread
        concat_root = 0x100,          ///< Output of \b this is root of a CONCAT tree
        no_indirect_collapse = 0x200, ///< Do not collapse \b this INDIRECT (via RuleIndirectCollapse)
        store_unmapped = 0x400,       ///< If STORE collapses to a stack Varnode, force it to be unmapped
        immed_copy = 0x800,           ///< Copy has propagated into input of \b this op
        store_aliasupdate = 0x1000    ///< If alias information for \b this STORE has been changed
    };

private:
    TypeOp* opcode;                      ///< Pointer to class providing behavioral details of the operation
    mutable uint4 flags;                 ///< Collection of boolean attributes on this op
    mutable uint4 addlflags;             ///< Additional boolean attributes for this op
    SeqNum start;                        ///< What instruction address is this attached to
    BlockBasic* parent;                  ///< Basic block in which this op is contained
    list<PcodeOp*>::iterator basiciter;  ///< Iterator within basic block
    list<PcodeOp*>::iterator insertiter; ///< Position in alive/dead list
    list<PcodeOp*>::iterator codeiter;   ///< Position in opcode list
    Varnode* output;                     ///< The one possible output Varnode of this op
    vector<Varnode*> inrefs;             ///< The ordered list of input Varnodes for this op

    // Only used by Funcdata
    void setOpcode(TypeOp* t_op); ///< Set the opcode for this PcodeOp
    void setOutput(Varnode* vn) {
        output = vn;
    } ///< Set the output Varnode of this op
    void clearInput(int4 slot) {
        inrefs[slot] = (Varnode*)0;
    } ///< Clear a specific input Varnode to \e null
    void setInput(Varnode* vn, int4 slot) {
        inrefs[slot] = vn;
    } ///< Set a specific input Varnode
    void setFlag(uint4 fl) {
        flags |= fl;
    } ///< Set specific boolean attribute(s) on this op
    void clearFlag(uint4 fl) {
        flags &= ~fl;
    } ///< Clear specific boolean attribute(s)
    void setAdditionalFlag(uint4 fl) {
        addlflags |= fl;
    } ///< Set specific boolean attribute
    void clearAdditionalFlag(uint4 fl) {
        addlflags &= ~fl;
    } ///< Clear specific boolean atribute
    void flipFlag(uint4 fl) {
        flags ^= fl;
    } ///< Flip the setting of specific boolean attribute(s)
    void setNumInputs(int4 num); ///< Make sure this op has \b num inputs
    void removeInput(int4 slot); ///< Eliminate a specific input Varnode
    void insertInput(int4 slot); ///< Make room for a new input Varnode at a specific position
    void setOrder(uintm ord) {
        start.setOrder(ord);
    } ///< Order this op within the ops for a single instruction
    void setParent(BlockBasic* p) {
        parent = p;
    } ///< Set the parent basic block of this op
    void setBasicIter(list<PcodeOp*>::iterator iter) {
        basiciter = iter;
    } ///< Store the iterator into this op's basic block

public:
    PcodeOp(int4 s, const SeqNum& sq); ///< Construct an unattached PcodeOp
    ~PcodeOp(void) {}                  ///< Destructor
    int4 numInput(void) const {
        return inrefs.size();
    } ///< Get the number of inputs to this op
    Varnode* getOut(void) {
        return output;
    } ///< Get the output Varnode of this op or \e null
    const Varnode* getOut(void) const {
        return (const Varnode*)output;
    } ///< Get the output Varnode of this op or \e null
    Varnode* getIn(int4 slot) {
        return inrefs[slot];
    } ///< Get a specific input Varnode to this op
    const Varnode* getIn(int4 slot) const {
        return (const Varnode*)inrefs[slot];
    } ///< Get a specific input Varnode to this op
    const BlockBasic* getParent(void) const {
        return (const BlockBasic*)parent;
    } ///< Get the parent basic block
    BlockBasic* getParent(void) {
        return parent;
    } ///< Get the parent basic block
    const Address& getAddr(void) const {
        return start.getAddr();
    } ///< Get the instruction address associated with this op
    uintm getTime(void) const {
        return start.getTime();
    } ///< Get the time index indicating when this op was created
    const SeqNum& getSeqNum(void) const {
        return start;
    } ///< Get the sequence number associated with this op
    /// Returns stable native operation flags for a portable High-Pcode graph snapshot.
    /// @return Native flags; process-local pointers are stored as separate stable references.
    uint4 getFlags(void) const {
        return flags;
    }
    /// Returns stable secondary operation flags for a portable High-Pcode graph snapshot.
    /// @return Native addlflags, which contain no pointer or owner identity.
    uint4 getAdditionalFlags(void) const {
        return addlflags;
    }
    list<PcodeOp*>::iterator getInsertIter(void) const {
        return insertiter;
    } ///< Get position within alive/dead list
    list<PcodeOp*>::iterator getBasicIter(void) const {
        return basiciter;
    } ///< Get position within basic block
    /// \brief Get the slot number of the indicated input varnode
    int4 getSlot(const Varnode* vn) const {
        int4 i, n;
        n = inrefs.size();
        for (i = 0; i < n; ++i)
            if (inrefs[i] == vn)
                break;
        return i;
    }
    int4 getRepeatSlot(const Varnode* vn, int4 firstSlot, list<PcodeOp*>::const_iterator iter) const;
    /// \brief Get the evaluation type of this op
    uint4 getEvalType(void) const {
        return (flags & (PcodeOp::unary | PcodeOp::binary | PcodeOp::special | PcodeOp::ternary));
    }
    /// \brief Get type which indicates unusual halt in control-flow
    uint4 getHaltType(void) const {
        return (flags & (PcodeOp::halt | PcodeOp::badinstruction | PcodeOp::unimplemented | PcodeOp::noreturn |
                         PcodeOp::missing));
    }
    bool isDead(void) const {
        return ((flags & PcodeOp::dead) != 0);
    } ///< Return \b true if this op is dead
    bool isAssignment(void) const {
        return (output != (Varnode*)0);
    } ///< Return \b true is this op has an output
    bool isCall(void) const {
        return ((flags & PcodeOp::call) != 0);
    } ///< Return \b true if this op indicates call semantics
    /// \brief Return \b true if this op acts as call but does not have a full specification
    bool isCallWithoutSpec(void) const {
        return ((flags & (PcodeOp::call | PcodeOp::has_callspec)) == PcodeOp::call);
    }
    bool isMarker(void) const {
        return ((flags & PcodeOp::marker) != 0);
    } ///< Return \b true is a special SSA form op
    bool isIndirectCreation(void) const {
        return ((flags & PcodeOp::indirect_creation) != 0);
    } ///< Return \b true if op creates a varnode indirectly
    bool isIndirectStore(void) const {
        return ((flags & PcodeOp::indirect_store) != 0);
    } ///< Return \b true if \b this INDIRECT is caused by STORE
    /// \brief Return \b true if this op is not directly represented in C output
    bool notPrinted(void) const {
        return ((flags & (PcodeOp::marker | PcodeOp::nonprinting | PcodeOp::noreturn)) != 0);
    }
    /// \brief Return \b true if this op produces a boolean output
    bool isBoolOutput(void) const {
        return ((flags & PcodeOp::booloutput) != 0);
    }
    bool isBranch(void) const {
        return ((flags & PcodeOp::branch) != 0);
    } ///< Return \b true if this op is a branch
    /// \brief Return \b true if this op is a call or branch
    bool isCallOrBranch(void) const {
        return ((flags & (PcodeOp::branch | PcodeOp::call)) != 0);
    }
    /// \brief Return \b true if this op breaks fall-thru flow
    bool isFlowBreak(void) const {
        return ((flags & (PcodeOp::branch | PcodeOp::returns)) != 0);
    }
    /// \brief Return \b true if this op flips the true/false meaning of its control-flow branching
    bool isBooleanFlip(void) const {
        return ((flags & PcodeOp::boolean_flip) != 0);
    }
    /// \brief Return \b true if the fall-thru branch is taken when the boolean input is true
    bool isFallthruTrue(void) const {
        return ((flags & PcodeOp::fallthru_true) != 0);
    }
    bool isCodeRef(void) const {
        return ((flags & PcodeOp::coderef) != 0);
    } ///< Return \b true if the first input is a code reference
    bool isInstructionStart(void) const {
        return ((flags & PcodeOp::startmark) != 0);
    } ///< Return \b true if this starts an instruction
    bool isBlockStart(void) const {
        return ((flags & PcodeOp::startbasic) != 0);
    } ///< Return \b true if this starts a basic block
    bool isModified(void) const {
        return ((addlflags & PcodeOp::modified) != 0);
    } ///< Return \b true if this is modified by the current action
    bool isMark(void) const {
        return ((flags & PcodeOp::mark) != 0);
    } ///< Return \b true if this op has been marked
    void setMark(void) const {
        flags |= PcodeOp::mark;
    } ///< Set the mark on this op
    bool isWarning(void) const {
        return ((addlflags & PcodeOp::warning) != 0);
    } ///< Return \b true if a warning has been generated for this op
    void clearMark(void) const {
        flags &= ~PcodeOp::mark;
    } ///< Clear any mark on this op
    bool isIndirectSource(void) const {
        return ((flags & PcodeOp::indirect_source) != 0);
    } ///< Return \b true if this causes an INDIRECT
    void setIndirectSource(void) {
        flags |= PcodeOp::indirect_source;
    } ///< Mark this op as source of INDIRECT
    void clearIndirectSource(void) {
        flags &= ~PcodeOp::indirect_source;
    } ///< Clear INDIRECT source flag
    bool isPtrFlow(void) const {
        return ((flags & PcodeOp::ptrflow) != 0);
    } ///< Return \b true if this produces/consumes ptrs
    void setPtrFlow(void) {
        flags |= PcodeOp::ptrflow;
    } ///< Mark this op as consuming/producing ptrs
    bool doesSpecialPropagation(void) const {
        return ((addlflags & PcodeOp::special_prop) != 0);
    } ///< Return \b true if this does datatype propagation
    bool doesSpecialPrinting(void) const {
        return ((addlflags & PcodeOp::special_print) != 0);
    } ///< Return \b true if this needs to special printing
    bool isIncidentalCopy(void) const {
        return ((addlflags & PcodeOp::incidental_copy) != 0);
    } ///< Return \b true if \b this COPY is \e incidental
    /// \brief Return \b true if output is 1-bit boolean
    bool isCalculatedBool(void) const {
        return ((flags & (PcodeOp::calculated_bool | PcodeOp::booloutput)) != 0);
    }
    /// \brief Return \b true if we have already examined this cpool
    bool isCpoolTransformed(void) const {
        return ((addlflags & PcodeOp::is_cpool_transformed) != 0);
    }
    bool isCollapsible(void) const; ///< Return \b true if this can be collapsed to a COPY of a constant
    bool stopsTypePropagation(void) const {
        return ((addlflags & stop_type_propagation) != 0);
    } ///< Is data-type propagation from below stopped
    void setStopTypePropagation(void) {
        addlflags |= stop_type_propagation;
    } ///< Stop data-type propagation from below
    void clearStopTypePropagation(void) {
        addlflags &= ~stop_type_propagation;
    } ///< Allow data-type propagation from below
    bool holdOutput(void) const {
        return ((addlflags & hold_output) != 0);
    } ///< If \b true, do not remove output as dead code
    void setHoldOutput(void) {
        addlflags |= hold_output;
    } ///< Prevent output from being removed as dead code
    bool isPartialRoot(void) const {
        return ((addlflags & concat_root) != 0);
    } ///< Output is root of CONCAT tree
    void setPartialRoot(void) {
        addlflags |= concat_root;
    } ///< Mark \b this as root of CONCAT tree
    bool isReturnCopy(void) const {
        return ((flags & return_copy) != 0);
    } ///< Is \b this a \e return form COPY
    bool noIndirectCollapse(void) const {
        return ((addlflags & no_indirect_collapse) != 0);
    } ///< Check if INDIRECT collapse is possible
    void setNoIndirectCollapse(void) {
        addlflags |= no_indirect_collapse;
    } ///< Prevent collapse of INDIRECT
    bool isStoreUnmapped(void) const {
        return ((addlflags & store_unmapped) != 0);
    } ///< Is STORE location supposed to be unmapped
    void setStoreUnmapped(void) const {
        addlflags |= store_unmapped;
    } ///< Mark that STORE location should be unmapped
    void setCopyImmed(int4 slot); ///< Mark that a COPY propagation from the immediate input block has happened
    bool
    hasCopyImmed(int4 slot) const; ///< Return \b true if a COPY propagation from an immediate input block has happened
    bool hasAliasUpdate(void) const {
        return ((addlflags & store_aliasupdate) != 0);
    } ///< Has alias information for \b this been updated
    void setAliasUpdate(void) {
        addlflags |= store_aliasupdate;
    } ///< Mark that there is new alias information for \b this op
    /// \brief Return \b true if this LOADs or STOREs from a dynamic \e spacebase pointer
    bool usesSpacebasePtr(void) const {
        return ((flags & PcodeOp::spacebase_ptr) != 0);
    }
    uintm getCseHash(void) const; ///< Return hash indicating possibility of common subexpression elimination
    bool isCseMatch(const PcodeOp* op) const; ///< Return \b true if this and \e op represent common subexpressions
    bool
    isMoveable(const PcodeOp* point) const; ///< Can \b this be moved to after \e point, without disturbing data-flow
    TypeOp* getOpcode(void) const {
        return opcode;
    } ///< Get the opcode for this op
    OpCode code(void) const {
        return opcode->getOpcode();
    } ///< Get the opcode id (enum) for this op
    bool isCommutative(void) const {
        return ((flags & PcodeOp::commutative) != 0);
    } ///< Return \b true if inputs commute
    uintb collapse(bool& markedInput) const;               ///< Calculate the constant output produced by this op
    uintb executeSimple(uintb* in, bool& evalError) const; ///< Execute \b this operation on the given input values
    void collapseConstantSymbol(Varnode* newConst) const;  ///< Propagate constant symbol from inputs to given output
    PcodeOp* nextOp(void) const;                 ///< Return the next op in the control-flow from this or \e null
    PcodeOp* previousOp(void) const;             ///< Return the previous op within this op's basic block or \e null
    PcodeOp* target(void) const;                 ///< Return starting op for instruction associated with this op
    uintb getNZMaskLocal(bool cliploop) const;   ///< Calculate known zero bits for output to this op
    int4 compareOrder(const PcodeOp* bop) const; ///< Compare the control-flow order of this and \e bop
    bool verifyMultNegOne(void) const;           ///< Check if \b this is CPUI_INT_MULT by -1
    void printRaw(ostream& s) const {
        opcode->printRaw(s, this);
    } ///< Print raw info about this op to stream
    const string& getOpName(void) const {
        return opcode->getName();
    } ///< Return the name of this op
    void printDebug(ostream& s) const;   ///< Print debug description of this op to stream
    void encode(Encoder& encoder) const; ///< Encode a description of \b this op to stream

    /// \brief Retrieve the PcodeOp encoded as the address \e addr
    static PcodeOp* getOpFromConst(const Address& addr) {
        return (PcodeOp*)(uintp)addr.getOffset();
    }

    Datatype* outputTypeLocal(void) const {
        return opcode->getOutputLocal(this);
    } ///< Calculate the local output type
    Datatype* inputTypeLocal(int4 slot) const {
        return opcode->getInputLocal(this, slot);
    } ///< Calculate the local input type
};

/// \brief A node in a tree structure of CPUI_PIECE operations
///
/// If a group of Varnodes are concatenated into a larger structure, this object is used to explicitly gather
/// the PcodeOps (and Varnodes) in the data-flow and view them as a unit. In a properly formed tree, for each
/// CPUI_PIECE operation, the addresses of the input Varnodes and the output Varnode align according to the
/// concatenation. Internal Varnodes can have only one descendant, but the leaf and the root Varnodes
/// can each have multiple descendants
class PieceNode {
    PcodeOp* pieceOp; ///< CPUI_PIECE operation combining this particular Varnode piece
    int4 slot;        ///< The particular slot of this Varnode within CPUI_PIECE
    int4 typeOffset;  ///< Byte offset into structure/array
    bool leaf;        ///< \b true if this is a leaf of the tree structure
public:
    PieceNode(PcodeOp* op, int4 sl, int4 off, bool l) {
        pieceOp = op;
        slot = sl;
        typeOffset = off;
        leaf = l;
    } ///< Constructor
    bool isLeaf(void) const {
        return leaf;
    } ///< Return \b true if \b this node is a leaf of the tree structure
    int4 getTypeOffset(void) const {
        return typeOffset;
    } ///< Get the byte offset of \b this node into the data-type
    int4 getSlot(void) const {
        return slot;
    } ///< Get the input slot associated with \b this node
    PcodeOp* getOp(void) const {
        return pieceOp;
    } ///< Get the PcodeOp reading \b this piece
    Varnode* getVarnode(void) const {
        return pieceOp->getIn(slot);
    } ///< Get the Varnode representing \b this piece
    static bool isLeaf(Varnode* rootVn, Varnode* vn, int4 typeOffset);
    static Varnode* findRoot(Varnode* vn);
    static void gatherPieces(vector<PieceNode>& stack, Varnode* rootVn, PcodeOp* op, int4 baseOffset, int4 rootOffset);
};

/// A map from sequence number (SeqNum) to PcodeOp
typedef map<SeqNum, PcodeOp*> PcodeOpTree;

/// \brief Container class for PcodeOps associated with a single function
///
/// The PcodeOp objects are maintained under multiple different sorting criteria to
/// facilitate quick access in various situations. The main sort (PcodeOpTree) is by
/// sequence number (SeqNum). PcodeOps are also grouped into \e alive and \e dead lists
/// to distinguish between raw p-code ops and those that are fully linked into control-flow.
/// Several lists group PcodeOps with important op-codes (like STORE and RETURN).
class PcodeOpBank {
    PcodeOpTree optree;                   ///< The main sequence number sort
    list<PcodeOp*> deadlist;              ///< List of \e dead PcodeOps
    list<PcodeOp*> alivelist;             ///< List of \e alive PcodeOps
    list<PcodeOp*> storelist;             ///< List of STORE PcodeOps
    list<PcodeOp*> loadlist;              ///< list of LOAD PcodeOps
    list<PcodeOp*> returnlist;            ///< List of RETURN PcodeOps
    list<PcodeOp*> useroplist;            ///< List of user-defined PcodeOps
    list<PcodeOp*> deadandgone;           ///< List of retired PcodeOps
    uintm uniqid;                         ///< Counter for producing unique id's for each op
    void addToCodeList(PcodeOp* op);      ///< Add given PcodeOp to specific op-code list
    void removeFromCodeList(PcodeOp* op); ///< Remove given PcodeOp from specific op-code list
    void clearCodeLists(void);            ///< Clear all op-code specific lists
public:
    void clear(void); ///< Clear all PcodeOps from \b this container
    /// Returns the number of all retained PcodeOps without traversing the sequence tree.
    /// @return All live and dead PcodeOps still owned by this bank.
    [[nodiscard]] std::size_t numAllOps(void) const {
        return optree.size();
    }
    /// Returns the number of PcodeOps currently linked into the executable control-flow graph.
    /// @return The alive PcodeOp count.
    [[nodiscard]] std::size_t numAliveOps(void) const {
        return alivelist.size();
    }
    PcodeOpBank(void) {
        uniqid = 0;
    } ///< Constructor
    ~PcodeOpBank(void) {
        clear();
    } ///< Destructor
    void setUniqId(uintm val) {
        uniqid = val;
    } ///< Set the unique id counter
    uintm getUniqId(void) const {
        return uniqid;
    } ///< Get the next unique id
    PcodeOp* create(int4 inputs, const Address& pc); ///< Create a PcodeOp with at a given Address
    PcodeOp* create(int4 inputs, const SeqNum& sq);  ///< Create a PcodeOp with a given sequence number
    void destroy(PcodeOp* op);                       ///< Destroy/retire the given PcodeOp
    void destroyDead(void);                          ///< Destroy/retire all PcodeOps in the \e dead list
    void changeOpcode(PcodeOp* op, TypeOp* newopc);  ///< Change the op-code for the given PcodeOp
    void markAlive(PcodeOp* op);                     ///< Mark the given PcodeOp as \e alive
    void markDead(PcodeOp* op);                      ///< Mark the given PcodeOp as \e dead
    void insertAfterDead(PcodeOp* op,
                         PcodeOp* prev); ///< Insert the given PcodeOp after a point in the \e dead list
    void moveSequenceDead(PcodeOp* firstop, PcodeOp* lastop, PcodeOp* prev);
    void markIncidentalCopy(PcodeOp* firstop,
                            PcodeOp* lastop); ///< Mark any COPY ops in the given range as \e incidental
    bool empty(void) const {
        return optree.empty();
    } ///< Return \b true if there are no PcodeOps in \b this container
    PcodeOp* target(const Address& addr) const;     ///< Find the first executing PcodeOp for a target address
    PcodeOp* findOp(const SeqNum& num) const;       ///< Find a PcodeOp by sequence number
    PcodeOp* findLastOp(const Address& addr) const; ///< Find the last PcodeOp in sequence for the given address
    PcodeOp* fallthru(const PcodeOp* op) const;     ///< Find the PcodeOp considered a \e fallthru of the given PcodeOp

    /// \brief Start of all PcodeOps in sequence number order
    PcodeOpTree::const_iterator beginAll(void) const {
        return optree.begin();
    }

    /// \brief End of all PcodeOps in sequence number order
    PcodeOpTree::const_iterator endAll(void) const {
        return optree.end();
    }

    /// \brief Start of all PcodeOps at one Address
    PcodeOpTree::const_iterator begin(const Address& addr) const;

    /// \brief End of all PcodeOps at one Address
    PcodeOpTree::const_iterator end(const Address& addr) const;

    /// \brief Start of all PcodeOps marked as \e alive
    list<PcodeOp*>::const_iterator beginAlive(void) const {
        return alivelist.begin();
    }

    /// \brief End of all PcodeOps marked as \e alive
    list<PcodeOp*>::const_iterator endAlive(void) const {
        return alivelist.end();
    }

    /// \brief Start of all PcodeOps marked as \e dead
    list<PcodeOp*>::const_iterator beginDead(void) const {
        return deadlist.begin();
    }

    /// \brief End of all PcodeOps marked as \e dead
    list<PcodeOp*>::const_iterator endDead(void) const {
        return deadlist.end();
    }

    /// \brief Start of all PcodeOps sharing the given op-code
    list<PcodeOp*>::const_iterator begin(OpCode opc) const;

    /// \brief End of all PcodeOps sharing the given op-code
    list<PcodeOp*>::const_iterator end(OpCode opc) const;
};

// Converted declaration source: cover_interface.cppm

class PcodeOp;
export class FlowBlock;
class Varnode;

/// \brief A set of PcodeOps that can be tested for Cover intersections
///
/// This is a set of PcodeOp objects, designed for quick intersection tests with a Cover.  The set is
/// lazily constructed via its populate() method at the time the first intersection test is needed.
/// Once an intersection has been established between a PcodeOp in \b this set and a Varnode Cover,
/// affectsTest() can do secondary testing to determine if the intersection should prevent merging.
class PcodeOpSet {
    friend class Cover;
    vector<PcodeOp*> opList; ///< Ops in this set, sorted on block index, then SeqNum::order
    vector<int4> blockStart; ///< Index of first op in each non-empty block
    bool is_pop;             ///< Has the populate() method been called
protected:
    void addOp(PcodeOp* op) {
        opList.push_back(op);
    } ///< Add a PcodeOp into the set
    void finalize(void); ///< Sort ops in the set into blocks
public:
    PcodeOpSet(void) {
        is_pop = false;
    }
    bool isPopulated(void) const {
        return is_pop;
    } ///< Return \b true if \b this set is populated
    virtual ~PcodeOpSet(void) {}

    /// \brief Populate the PcodeOp object in \b this set
    ///
    /// Call-back to the owner to lazily add PcodeOps to \b this set.  The override method calls addOp() for
    /// each PcodeOp it wants to add, then calls finalize() to make \b this set ready for intersection tests.
    virtual void populate(void) = 0;

    /// \brief (Secondary) test that the given PcodeOp affects the Varnode
    ///
    /// This method is called after an intersection of a PcodeOp in \b this set with a Varnode Cover has been
    /// determined.  This allows the owner to make a final determination if merging should be prevented.
    /// \param op is the PcodeOp that intersects with the Varnode Cover
    /// \param vn is the Varnode whose Cover is intersected
    /// \return \b true if merging should be prevented
    virtual bool affectsTest(PcodeOp* op, Varnode* vn) const = 0;

    void clear(void) {
        is_pop = false;
        opList.clear();
        blockStart.clear();
    } ///< Clear all PcodeOps in \b this
    static bool compareByBlock(const PcodeOp* a, const PcodeOp* b); ///< Compare PcodeOps for \b this set
};

/// \brief The topological scope of a variable within a basic block
///
/// Within a basic block, the topological scope of a variable can be considered
/// a contiguous range of p-code operations. This range can be described with
/// a \e start and \e stop PcodeOp object, indicating all p-code operations between
/// the two inclusive.  The \e start and \e stop may hold special encodings meaning:
///   - From the beginning of the block
///   - To the end of the block
class CoverBlock {
    const PcodeOp* start; ///< Beginning of the range
    const PcodeOp* stop;  ///< End of the range
public:
    CoverBlock(void) {
        start = (const PcodeOp*)0;
        stop = (const PcodeOp*)0;
    } ///< Construct empty/uncovered block
    static uintm getUIndex(const PcodeOp* op); ///< Get the comparison index for a PcodeOp
    const PcodeOp* getStart(void) const {
        return start;
    } ///< Get the start of the range
    const PcodeOp* getStop(void) const {
        return stop;
    } ///< Get the end of the range
    void clear(void) {
        start = (const PcodeOp*)0;
        stop = (const PcodeOp*)0;
    } ///< Clear \b this block to empty/uncovered
    void setAll(void) {
        start = (const PcodeOp*)0;
        stop = (const PcodeOp*)1;
    } ///< Mark whole block as covered
    void setBegin(const PcodeOp* begin) {
        start = begin;
        if (stop == (const PcodeOp*)0)
            stop = (const PcodeOp*)1;
    } ///< Reset start of range
    void setEnd(const PcodeOp* end) {
        stop = end;
    } ///< Reset end of range
    int4 intersect(const CoverBlock& op2) const; ///< Compute intersection with another CoverBlock
    bool empty(void) const {
        return ((start == (const PcodeOp*)0) && (stop == (const PcodeOp*)0));
    } ///< Return \b true if \b this is empty/uncovered
    bool contain(const PcodeOp* point) const;  ///< Check containment of given point
    int4 boundary(const PcodeOp* point) const; ///< Characterize given point as boundary
    void merge(const CoverBlock& op2);         ///< Merge another CoverBlock into \b this
    void print(ostream& s) const;              ///< Dump a description to stream
};

/// \brief A description of the topological scope of a single variable object
///
/// The \b topological \b scope of a variable within a function is the set of
/// locations within the code of the function where that variable holds a variable.
/// For the decompiler, a high-level variable in this sense, HighVariable, is a collection
/// of Varnode objects.  In order to merge Varnodes into a HighVariable, the topological
/// scope of each Varnode must not intersect because that would mean the high-level variable
/// holds different values at the same point in the function.
///
/// Internally this is implemented as a map from basic block to their non-empty CoverBlock
class Cover {
    map<int4, CoverBlock> cover;             ///< block index -> CoverBlock
    static const CoverBlock emptyBlock;      ///< Global empty CoverBlock for blocks not covered by \b this
    void addRefRecurse(const FlowBlock* bl); ///< Fill-in \b this recursively from the given block
public:
    void clear(void) {
        cover.clear();
    } ///< Clear \b this to an empty Cover
    int4 compareTo(const Cover& op2) const;        ///< Give ordering of \b this and another Cover
    const CoverBlock& getCoverBlock(int4 i) const; ///< Get the CoverBlock corresponding to the i-th block
    int4 intersect(const Cover& op2) const;        ///< Characterize the intersection between \b this and another Cover.
    int4 intersectByBlock(int4 blk, const Cover& op2) const; ///< Characterize the intersection on a specific block
    void intersectList(vector<int4>& listout, const Cover& op2, int4 level) const;
    bool intersect(const PcodeOpSet& opSet,
                   Varnode* rep) const; ///< Does \b this cover any PcodeOp in the given PcodeOpSet
    bool contain(const PcodeOp* op, int4 max) const;
    int4 containVarnodeDef(const Varnode* vn) const;
    void merge(const Cover& op2);        ///< Merge \b this with another Cover block by block
    void rebuild(const Varnode* vn);     ///< Reset \b this based on def-use of a single Varnode
    void addDefPoint(const Varnode* vn); ///< Reset to the single point where the given Varnode is defined
    void addRefPoint(const PcodeOp* ref, const Varnode* vn); ///< Add a variable read to \b this Cover
    //  void remove_refpoint(const PcodeOp *ref,const Varnode *vn) {
    //    rebuild(vn); }		// Cheap but inefficient
    void print(ostream& s) const; ///< Dump a description of \b this cover to stream
    map<int4, CoverBlock>::const_iterator begin(void) const {
        return cover.begin();
    } ///< Get beginning of CoverBlocks
    map<int4, CoverBlock>::const_iterator end(void) const {
        return cover.end();
    } ///< Get end of CoverBlocks
};

// Converted declaration source: varnode_interface.cppm

class HighVariable;

class Varnode; // Forward declaration
class VarnodeBank;
class Merge;
class Funcdata;
class SymbolEntry;
class ValueSet;

extern AttributeId ATTRIB_ADDRTIED; ///< Marshaling attribute "addrtied"
extern AttributeId ATTRIB_GRP;      ///< Marshaling attribute "grp"
extern AttributeId ATTRIB_INPUT;    ///< Marshaling attribute "input"
extern AttributeId ATTRIB_PERSISTS; ///< Marshaling attribute "persists"
extern AttributeId ATTRIB_UNAFF;    ///< Marshaling attribute "unaff"

/// \brief Compare two Varnode pointers by location then definition
struct VarnodeCompareLocDef {
    bool operator()(const Varnode* a, const Varnode* b) const; ///< Functional comparison operator
};

/// \brief Compare two Varnode pointers by definition then location
struct VarnodeCompareDefLoc {
    bool operator()(const Varnode* a, const Varnode* b) const; ///< Functional comparison operator
};

/// A set of Varnodes sorted by location (then by definition)
typedef set<Varnode*, VarnodeCompareLocDef> VarnodeLocSet;

/// A set of Varnodes sorted by definition (then location)
typedef set<Varnode*, VarnodeCompareDefLoc> VarnodeDefSet;

/// \brief A low-level variable or contiguous set of bytes described by an Address and a size
///
/// A Varnode is the fundemental \e variable in the p-code language model.  A Varnode
/// represents anything that holds data, including registers, stack locations,
/// global RAM locations, and constants.  It is described most simply as a storage
/// location for some number of bytes, and is identified by
///    - an Address  (an AddrSpace and an offset into that space) and
///    - a size in bytes
///
/// In its raw form, the Varnode is referred to as \b free, and this pair uniquely identifies
/// the Varnode, as determined by its comparison operators.  In terms of the
/// Static Single Assignment (SSA) form for the decompiler analysis, the Varnode class also
/// represents a node in the tree. In this case the Varnode is not free, and
/// each individual write to a storage location, as per SSA form, creates a unique Varnode, which
/// is represented by a separate instance, so there may be multiple Varnode instances
/// with the same Address and size.
class Varnode {
public:
    /// There are a large number of boolean attributes that can be placed on a Varnode.
    /// Some are calculated and maintained by the friend classes Funcdata and VarnodeBank,
    /// and others can be set and cleared publicly by separate subsystems.
    enum varnode_flags {
        mark = 0x01,       ///< Prevents infinite loops
        constant = 0x02,   ///< The varnode is constant
        annotation = 0x04, ///< This varnode is an annotation and has no dataflow
        input = 0x08,      ///< This varnode has no ancestor
        written = 0x10,    ///< This varnode has a defining op (def is nonzero)
        insert = 0x20,     ///< This varnode has been inserted in a tree
                           ///< This means the varnode is the output of an op \e or
                           ///< The output is a constant \e or the output is an input
        implied = 0x40,    ///< This varnode is a temporary variable
        explict = 0x80,    ///< This varnode \e CANNOT be a temporary variable

        typelock = 0x100,     ///< The Dataype of the Varnode is locked
        namelock = 0x200,     ///< The Name of the Varnode is locked
        nolocalalias = 0x400, ///< There are no aliases pointing to this varnode
        volatil = 0x800,      ///< This varnode's value is volatile

        externref = 0x1000,     ///< Varnode address is specially mapped by the loader
        readonly = 0x2000,      ///< Varnode is stored at a readonly location
        persist = 0x4000,       ///< Persists after (and before) function
        addrtied = 0x8000,      ///< High-level variable is tied to address
        unaffected = 0x10000,   ///< Input which is unaffected by the function
        spacebase = 0x20000,    ///< This is a base register for an address space
        indirectonly = 0x40000, ///< If all uses of illegalinput varnode are inputs to INDIRECT
        directwrite = 0x80000,  ///< (could be) Directly affected by a valid input
        addrforce = 0x100000,   ///< Varnode is used to force variable into an address

        mapped = 0x200000,            ///< Varnode has a database entry associated with it
        indirect_creation = 0x400000, ///< The value in this Varnode is created indirectly
        return_address = 0x800000,    ///< Is the varnode storage for a return address
        coverdirty = 0x1000000,       ///< Cover is not upto date
        precislo = 0x2000000,         ///< Is this Varnode the low part of a double precision value
        precishi = 0x4000000,         ///< Is this Varnode the high part of a double precision value
        indirectstorage = 0x8000000,  ///< Is this Varnode storing a pointer to the actual symbol
        hiddenretparm = 0x10000000,   ///< Does this varnode point to the return value storage location
        incidental_copy = 0x20000000, ///< Do copies of this varnode happen as a side-effect
        autolive_hold = 0x40000000,   ///< Temporarily block dead-code removal of \b this
        proto_partial = 0x80000000    ///< Varnode is getting PIECEd together into an (unmapped) structure
    };
    /// Additional boolean properties on a Varnode
    enum addl_flags {
        activeheritage = 0x01,         ///< The varnode is actively being heritaged
        writemask = 0x02,              ///< Should not be considered a write in heritage calculation
        vacconsume = 0x04,             ///< Vacuous consume
        lisconsume = 0x08,             ///< In consume worklist
        symcheck_incomplete = 0x20,    ///< Checked for symbol reference, but may require an additional check
        symcheck_complete = 0x30,      ///< Checked for symbol reference
        ptrflow = 0x40,                ///< If this varnode flows to or from a pointer
        unsignedprint = 0x80,          ///< Constant that must be explicitly printed as an unsigned token
        longprint = 0x100,             ///< Constant that must be explicitly printed as a \e long integer token
        stack_store = 0x200,           ///< Created by an explicit STORE
        locked_input = 0x400,          ///< Input that exists even if its unused
        spacebase_placeholder = 0x800, ///< This varnode is inserted artificially to track a register
                                       ///< value at a specific point in the code
        stop_uppropagation = 0x1000,   ///< Data-types do not propagate from an output into \b this
        has_implied_field = 0x2000     ///< The varnode is implied but also has a data-type that needs resolution
    };

private:
    mutable uint4 flags; ///< The collection of boolean attributes for this Varnode
    int4 size;           ///< Size of the Varnode in bytes
    uint4 create_index;  ///< A unique one-up index assigned to Varnode at its creation
    int2 mergegroup;     ///< Which group of forced merges does this Varnode belong to
    uint2 addlflags;     ///< Additional flags
    Address loc;         ///< Storage location (or constant value) of the Varnode

    // Heritage fields
    PcodeOp* def;                    ///< The defining operation of this Varnode
    HighVariable* high;              ///< High-level variable of which this is an instantiation
    SymbolEntry* mapentry;           ///< cached SymbolEntry associated with Varnode
    Datatype* type;                  ///< Datatype associated with this varnode
    VarnodeLocSet::iterator lociter; ///< Iterator into VarnodeBank sorted by location
    VarnodeDefSet::iterator defiter; ///< Iterator into VarnodeBank sorted by definition
    list<PcodeOp*> descend;          ///< List of every op using this varnode as input
    mutable Cover* cover;            ///< Addresses covered by the def->use of this Varnode
    mutable union {
        Datatype* dataType; ///< Temporary data-type associated with \b this for use in type propagate algorithm
        ValueSet* valueSet; ///< Value set associated with \b this when performing Value Set Analysis
    } temp;                 ///< Temporary storage for analysis algorithms
    uintb consumed;         ///< What parts of this varnode are used
    uintb nzm;              ///< Which bits do we know are zero
    friend class VarnodeBank;
    friend class Merge;
    friend class Funcdata;
    friend class CloneBlockOps;
    void updateCover(void) const;    ///< Internal function for update coverage information
    void calcCover(void) const;      ///< Turn on the Cover object for this Varnode
    void clearCover(void) const;     ///< Turn off any coverage information
    void setFlags(uint4 fl) const;   ///< Internal method for setting boolean attributes
    void clearFlags(uint4 fl) const; ///< Internal method for clearing boolean attributes
    void clearSymbolLinks(void);     ///< Clear any Symbol attached to \b this Varnode
    void setUnaffected(void) {
        setFlags(Varnode::unaffected);
    } ///< Mark Varnode as \e unaffected
    // These functions should be only private things used by VarnodeBank
    void setInput(void) {
        setFlags(Varnode::input | Varnode::coverdirty);
    } ///< Mark Varnode as \e input
    void setDef(PcodeOp* op);                              ///< Set the defining PcodeOp of this Varnode
    bool setSymbolProperties(SymbolEntry* entry);          ///< Set properties from the given Symbol to \b this Varnode
    void setSymbolEntry(SymbolEntry* entry);               ///< Attach a Symbol to \b this Varnode
    void setSymbolReference(SymbolEntry* entry, int4 off); ///< Attach a Symbol reference to \b this
    void addDescend(PcodeOp* op);           ///< Add a descendant (reading) PcodeOp to this Varnode's list
    void eraseDescend(PcodeOp* op);         ///< Erase a descendant (reading) PcodeOp from this Varnode's list
    void destroyDescend(void);              ///< Clear all descendant (reading) PcodeOps
    void replaceInHigh(Varnode* replacevn); ///< Swap the given Varnode into the HighVariable for \b this
public:
    // only to be used by HighVariable
    void setHigh(HighVariable* tv, int2 mg) {
        high = tv;
        mergegroup = mg;
    } ///< Set the HighVariable owning this Varnode

    const Address& getAddr(void) const {
        return (const Address&)loc;
    } ///< Get the storage Address
    AddrSpace* getSpace(void) const {
        return loc.getSpace();
    } ///< Get the AddrSpace storing this Varnode
    AddrSpace* getSpaceFromConst(void) const; ///< Get AddrSpace from \b this encoded constant Varnode
    uintb getOffset(void) const {
        return loc.getOffset();
    } ///< Get the offset (within its AddrSpace) where this is stored
    int4 getSize(void) const {
        return size;
    } ///< Get the number of bytes this Varnode stores
    int2 getMergeGroup(void) const {
        return mergegroup;
    } ///< Get the \e forced \e merge group of this Varnode
    PcodeOp* getDef(void) {
        return def;
    } ///< Get the defining PcodeOp of this Varnode
    const PcodeOp* getDef(void) const {
        return (const PcodeOp*)def;
    } ///< Get the defining PcodeOp
    HighVariable* getHigh(void) const; ///< Get the high-level variable associated with this Varnode
    SymbolEntry* getSymbolEntry(void) const {
        return mapentry;
    } ///< Get symbol and scope information associated with this Varnode
    uint4 getFlags(void) const {
        return flags;
    } ///< Get all the boolean attributes
    /// Returns the secondary flag bits used by portable High-Pcode graph snapshots.
    /// @return Native addlflags; this value carries no pointer or ownership data.
    uint2 getAdditionalFlags(void) const {
        return addlflags;
    }
    Datatype* getType(void) const {
        return type;
    } ///< Get the Datatype associated with this Varnode
    Datatype* getTypeDefFacing(void) const; ///< Return the data-type of \b this when it is written to
    Datatype*
    getTypeReadFacing(const PcodeOp* op) const; ///< Get the data-type of \b this when it is read by the given PcodeOp
    Datatype* getHighTypeDefFacing(void) const; ///< Return the data-type of the HighVariable when \b this is written to
    Datatype* getHighTypeReadFacing(
        const PcodeOp* op) const; ///< Return data-type of the HighVariable when read by the given PcodeOp
    void setTempType(Datatype* t) const {
        temp.dataType = t;
    } ///< Set the temporary Datatype
    Datatype* getTempType(void) const {
        return temp.dataType;
    } ///< Get the temporary Datatype (used during type propagation)
    void setValueSet(ValueSet* v) const {
        temp.valueSet = v;
    } ///< Set the temporary ValueSet record
    ValueSet* getValueSet(void) const {
        return temp.valueSet;
    } ///< Get the temporary ValueSet record
    uint4 getCreateIndex(void) const {
        return create_index;
    } ///< Get the creation index
    Cover* getCover(void) const {
        updateCover();
        return cover;
    } ///< Get Varnode coverage information
    list<PcodeOp*>::const_iterator beginDescend(void) const {
        return descend.begin();
    } ///< Get iterator to list of syntax tree descendants (reads)
    list<PcodeOp*>::const_iterator endDescend(void) const {
        return descend.end();
    } ///< Get the end iterator to list of descendants
    uintb getConsume(void) const {
        return consumed;
    } ///< Get mask of consumed bits
    void setConsume(uintb val) {
        consumed = val;
    } ///< Set the mask of consumed bits (used by dead-code algorithm)
    bool isConsumeList(void) const {
        return ((addlflags & Varnode::lisconsume) != 0);
    } ///< Get marker used by dead-code algorithm
    bool isConsumeVacuous(void) const {
        return ((addlflags & Varnode::vacconsume) != 0);
    } ///< Get marker used by dead-code algorithm
    void setConsumeList(void) {
        addlflags |= Varnode::lisconsume;
    } ///< Set marker used by dead-code algorithm
    void setConsumeVacuous(void) {
        addlflags |= Varnode::vacconsume;
    } ///< Set marker used by dead-code algorithm
    void clearConsumeList(void) {
        addlflags &= ~Varnode::lisconsume;
    } ///< Clear marker used by dead-code algorithm
    void clearConsumeVacuous(void) {
        addlflags &= ~Varnode::vacconsume;
    } ///< Clear marker used by dead-code algorithm
    PcodeOp* loneDescend(void) const; ///< Return unique reading PcodeOp, or \b null if there are zero or more than 1
    Address getUsePoint(const Funcdata& fd) const; ///< Get Address when this Varnode first comes into scope
    int4 printRawNoMarkup(ostream& s) const;       ///< Print a simple identifier for the Varnode
    void
    printRaw(ostream& s) const; ///< Print a simple identifier plus additional info identifying Varnode with SSA form
    void printCover(ostream& s) const;               ///< Print raw coverage info about the Varnode
    void printInfo(ostream& s) const;                ///< Print raw attribute info about the Varnode
    Varnode(int4 s, const Address& m, Datatype* dt); ///< Construct a \e free Varnode
    bool operator<(const Varnode& op2) const;        ///< Comparison operator on Varnode
    bool operator==(const Varnode& op2) const;       ///< Equality operator
    bool operator!=(const Varnode& op2) const {
        return !operator==(op2);
    } ///< Inequality operator
    ~Varnode(void);                                             ///< Destructor
    bool intersects(const Varnode& op) const;                   ///< Return \b true if the storage locations intersect
    bool intersects(const Address& op2loc, int4 op2size) const; ///< Check intersection against an Address range
    int4 contains(const Varnode& op) const; ///< Return info about the containment of \e op in \b this
    int4 characterizeOverlap(
        const Varnode& op) const; ///< Return 0, 1, or 2 for "no overlap", "partial overlap", "identical storage"
    int4 overlap(const Varnode& op) const; ///< Return relative point of overlap between two Varnodes
    int4 overlapJoin(const Varnode& op)
        const; ///< Return relative point of overlap, where the given Varnode may be in the \e join space
    int4 overlap(const Address& op2loc,
                 int4 op2size) const; ///< Return relative point of overlap with Address range
    uintb getNZMask(void) const {
        return nzm;
    } ///< Get the mask of bits within \b this that are known to be zero
    int4 termOrder(const Varnode* op) const;             ///< Compare two Varnodes based on their term order
    void printRawHeritage(ostream& s, int4 depth) const; ///< Print a simple SSA subtree rooted at \b this
    bool isAnnotation(void) const {
        return ((flags & Varnode::annotation) != 0);
    } ///< Is \b this an annotation?
    bool isImplied(void) const {
        return ((flags & Varnode::implied) != 0);
    } ///< Is \b this an implied variable?
    bool isExplicit(void) const {
        return ((flags & Varnode::explict) != 0);
    } ///< Is \b this an explicitly printed variable?
    bool isConstant(void) const {
        return ((flags & Varnode::constant) != 0);
    } ///< Is \b this a constant?
    bool isFree(void) const {
        return ((flags & (Varnode::written | Varnode::input)) == 0);
    } ///< Is \b this free, not in SSA form?
    bool isInput(void) const {
        return ((flags & Varnode::input) != 0);
    } ///< Is \b this an SSA input node?
    bool isIllegalInput(void) const {
        return ((flags & (Varnode::input | Varnode::directwrite)) == Varnode::input);
    } ///< Is \b this an abnormal input to the function?
    bool isIndirectOnly(void) const {
        return ((flags & Varnode::indirectonly) != 0);
    } ///< Is \b this read only by INDIRECT operations?
    bool isExternalRef(void) const {
        return ((flags & Varnode::externref) != 0);
    } ///< Is \b this storage location mapped by the loader to an external location?
    bool hasActionProperty(void) const {
        return ((flags & (Varnode::readonly | Varnode::volatil)) != 0);
    } ///< Will this Varnode be replaced dynamically?
    bool isReadOnly(void) const {
        return ((flags & Varnode::readonly) != 0);
    } ///< Is \b this a read-only storage location?
    bool isVolatile(void) const {
        return ((flags & Varnode::volatil) != 0);
    } ///< Is \b this a volatile storage location?
    bool isPersist(void) const {
        return ((flags & Varnode::persist) != 0);
    } ///< Does \b this storage location persist beyond the end of the function?
    bool isDirectWrite(void) const {
        return ((flags & Varnode::directwrite) != 0);
    } ///< Is \b this value affected by a legitimate function input

    /// Are all Varnodes at this storage location components of the same high-level variable?
    bool isAddrTied(void) const {
        return ((flags & (Varnode::addrtied | Varnode::insert)) == (Varnode::addrtied | Varnode::insert));
    }
    bool isAddrForce(void) const {
        return ((flags & Varnode::addrforce) != 0);
    } ///< Is \b this value forced into a particular storage location?
    bool isAutoLive(void) const {
        return ((flags & (Varnode::addrforce | Varnode::autolive_hold)) != 0);
    } ///< Is \b this varnode exempt from dead-code removal?
    bool isAutoLiveHold(void) const {
        return ((flags & Varnode::autolive_hold) != 0);
    } ///< Is there a temporary hold on dead-code removal?
    bool isMapped(void) const {
        return ((flags & Varnode::mapped) != 0);
    } ///< Is there or should be formal symbol information associated with \b this?
    bool isUnaffected(void) const {
        return ((flags & Varnode::unaffected) != 0);
    } ///< Is \b this a value that is supposed to be preserved across the function?
    bool isSpacebase(void) const {
        return ((flags & Varnode::spacebase) != 0);
    } ///< Is this location used to store the base point for a virtual address space?
    bool isReturnAddress(void) const {
        return ((flags & Varnode::return_address) != 0);
    } ///< Is this storage for a calls return address?
    bool isProtoPartial(void) const {
        return ((flags & Varnode::proto_partial) != 0);
    } ///< Is \b this getting pieced together into a larger whole
    uint4 getSymbolCheck(void) const {
        return addlflags & symcheck_complete;
    } ///< Get state of checks for \b this as constant symbol reference
    bool isPtrFlow(void) const {
        return ((addlflags & Varnode::ptrflow) != 0);
    } ///< Does this varnode flow to or from a known pointer
    bool isSpacebasePlaceholder(void) const {
        return ((addlflags & Varnode::spacebase_placeholder) != 0);
    } ///< Is \b this used specifically to track stackpointer values?
    bool hasNoLocalAlias(void) const {
        return ((flags & Varnode::nolocalalias) != 0);
    } ///< Are there (not) any local pointers that might affect \b this?
    bool isMark(void) const {
        return ((flags & Varnode::mark) != 0);
    } ///< Has \b this been visited by the current algorithm?
    bool isActiveHeritage(void) const {
        return ((addlflags & Varnode::activeheritage) != 0);
    } ///< Is \b this currently being traced by the Heritage algorithm?
    bool isStackStore(void) const {
        return ((addlflags & Varnode::stack_store) != 0);
    } ///< Was this originally produced by an explicit STORE
    bool isLockedInput(void) const {
        return ((addlflags & Varnode::locked_input) != 0);
    } ///< Is always an input, even if unused
    bool stopsUpPropagation(void) const {
        return ((addlflags & Varnode::stop_uppropagation) != 0);
    } ///< Is data-type propagation stopped
    bool hasImpliedField(void) const {
        return ((addlflags & Varnode::has_implied_field) != 0);
    } ///< Does \b this have an implied field

    /// Is \b this just a special placeholder representing INDIRECT creation?
    bool isIndirectZero(void) const {
        return ((flags & (Varnode::indirect_creation | Varnode::constant)) ==
                (Varnode::indirect_creation | Varnode::constant));
    }

    /// Is this Varnode \b created indirectly by a CALL operation?
    bool isExtraOut(void) const {
        return ((flags & (Varnode::indirect_creation | Varnode::addrtied)) == Varnode::indirect_creation);
    }
    bool isPrecisLo(void) const {
        return ((flags & Varnode::precislo) != 0);
    } ///< Is \b this the low portion of a double precision value?
    bool isPrecisHi(void) const {
        return ((flags & Varnode::precishi) != 0);
    } ///< Is \b this the high portion of a double precision value?
    bool isIncidentalCopy(void) const {
        return ((flags & Varnode::incidental_copy) != 0);
    } ///< Does this varnode get copied as a side-effect
    bool isWriteMask(void) const {
        return ((addlflags & Varnode::writemask) != 0);
    } ///< Is \b this (not) considered a true write location when calculating SSA form?
    bool isUnsignedPrint(void) const {
        return ((addlflags & Varnode::unsignedprint) != 0);
    } ///< Must \b this be printed as unsigned
    bool isLongPrint(void) const {
        return ((addlflags & Varnode::longprint) != 0);
    } ///< Must \b this be printed as a \e long token
    bool isWritten(void) const {
        return ((flags & Varnode::written) != 0);
    } ///< Does \b this have a defining write operation?

    /// Does \b this have Cover information?
    bool hasCover(void) const {
        return ((flags & (Varnode::constant | Varnode::annotation | Varnode::insert)) == Varnode::insert);
    }
    bool hasNoDescend(void) const {
        return descend.empty();
    } ///< Return \b true if nothing reads this Varnode

    /// Return \b true if \b this is a constant with value \b val
    bool constantMatch(uintb val) const {
        if (!isConstant())
            return false;
        return (loc.getOffset() == val);
    }

    bool isConstantExtended(uint8* val) const; ///< Is \b this an (extended) constant
    bool isEventualConstant(int4 maxBinary,
                            int4 maxLoad) const; ///< Will \b this Varnode ultimately collapse to a constant

    /// Return \b true if this Varnode is linked into the SSA tree
    bool isHeritageKnown(void) const {
        return ((flags & (Varnode::insert | Varnode::constant | Varnode::annotation)) != 0);
    }
    bool isTypeLock(void) const {
        return ((flags & Varnode::typelock) != 0);
    } ///< Does \b this have a locked Datatype?
    bool isNameLock(void) const {
        return ((flags & Varnode::namelock) != 0);
    } ///< Does \b this have a locked name?
    void setActiveHeritage(void) {
        addlflags |= Varnode::activeheritage;
    } ///< Mark \b this as currently being linked into the SSA tree
    void clearActiveHeritage(void) {
        addlflags &= ~Varnode::activeheritage;
    } ///< Mark \b this as not (actively) being linked into the SSA tree
    void setMark(void) const {
        flags |= Varnode::mark;
    } ///< Mark this Varnode for breadcrumb algorithms
    void clearMark(void) const {
        flags &= ~Varnode::mark;
    } ///< Clear the mark on this Varnode
    void setDirectWrite(void) {
        flags |= Varnode::directwrite;
    } ///< Mark \b this as directly affected by a legal input
    void clearDirectWrite(void) {
        flags &= ~Varnode::directwrite;
    } ///< Mark \b this as not directly affected by a legal input
    void setAddrForce(void) {
        setFlags(Varnode::addrforce);
    } ///< Mark as forcing a value into \b this particular storage location
    void clearAddrForce(void) {
        clearFlags(Varnode::addrforce);
    } ///< Clear the forcing attribute
    void setImplied(void) {
        setFlags(Varnode::implied);
    } ///< Mark \b this as an \e implied variable in the final C source
    void clearImplied(void) {
        clearFlags(Varnode::implied);
    } ///< Clear the \e implied mark on this Varnode
    void setExplicit(void) {
        setFlags(Varnode::explict);
    } ///< Mark \b this as an \e explicit variable in the final C source
    void clearExplicit(void) {
        clearFlags(Varnode::explict);
    } ///< Clear the \e explicit mark on this Varnode
    void setReturnAddress(void) {
        flags |= Varnode::return_address;
    } ///< Mark as storage location for a return address
    void clearReturnAddress(void) {
        flags &= ~Varnode::return_address;
    } ///< Clear return address attribute
    void setSymbolCheck(uint4 val) {
        addlflags = (addlflags & ~symcheck_complete) | (val & symcheck_complete);
    } ///< Set state of checks for a constant symbol reference
    void setPtrFlow(void) {
        addlflags |= Varnode::ptrflow;
    } ///< Set \b this as flowing to or from pointer
    void clearPtrFlow(void) {
        addlflags &= ~Varnode::ptrflow;
    } ///< Indicate that this varnode is not flowing to or from pointer
    void setSpacebasePlaceholder(void) {
        addlflags |= Varnode::spacebase_placeholder;
    } ///< Mark \b this as a special Varnode for tracking stackpointer values
    void clearSpacebasePlaceholder(void) {
        addlflags &= ~Varnode::spacebase_placeholder;
    } ///< Clear the stackpointer tracking mark
    void setPrecisLo(void) {
        setFlags(Varnode::precislo);
    } ///< Mark \b this as the low portion of a double precision value
    void clearPrecisLo(void) {
        clearFlags(Varnode::precislo);
    } ///< Clear the mark indicating a double precision portion
    void setPrecisHi(void) {
        setFlags(Varnode::precishi);
    } ///< Mark \b this as the high portion of a double precision value
    void clearPrecisHi(void) {
        clearFlags(Varnode::precishi);
    } ///< Clear the mark indicating a double precision portion
    void setWriteMask(void) {
        addlflags |= Varnode::writemask;
    } ///< Mark \b this as not a true \e write when computing SSA form
    void clearWriteMask(void) {
        addlflags &= ~Varnode::writemask;
    } ///< Clear the mark indicating \b this is not a true write
    void setAutoLiveHold(void) {
        flags |= Varnode::autolive_hold;
    } ///< Place temporary hold on dead code removal
    void clearAutoLiveHold(void) {
        flags &= ~Varnode::autolive_hold;
    } ///< Clear temporary hold on dead code removal
    void setProtoPartial(void) {
        flags |= Varnode::proto_partial;
    } ///< Mark \b this gets pieced into larger structure
    void clearProtoPartial(void) {
        flags &= ~Varnode::proto_partial;
    } ///< Clear mark indicating \b this gets pieced into larger structure
    void setUnsignedPrint(void) {
        addlflags |= Varnode::unsignedprint;
    } ///< Force \b this to be printed as unsigned
    void setLongPrint(void) {
        addlflags |= Varnode::longprint;
    } ///< Force \b this to be printed as a \e long token
    void setStopUpPropagation(void) {
        addlflags |= Varnode::stop_uppropagation;
    } ///< Stop up-propagation thru \b this
    void clearStopUpPropagation(void) {
        addlflags &= ~Varnode::stop_uppropagation;
    } ///< Stop up-propagation thru \b this
    void setImpliedField(void) {
        addlflags |= Varnode::has_implied_field;
    } ///< Mark \b this as having an implied field
    bool updateType(Datatype* ct);                       ///< Set the Datatype if not locked
    bool updateType(Datatype* ct, bool lock, bool over); ///< (Possibly) set the Datatype given various restrictions
    void setStackStore(void) {
        addlflags |= Varnode::stack_store;
    } ///< Mark as produced by explicit CPUI_STORE
    void setLockedInput(void) {
        addlflags |= Varnode::locked_input;
    } ///< Mark as existing input, even if unused
    void copySymbol(const Varnode* vn);            ///< Copy symbol info from \b vn
    void copySymbolIfValid(const Varnode* vn);     ///< Copy symbol info from \b vn if constant value matches
    Datatype* getLocalType(bool& blockup) const;   ///< Calculate type of Varnode based on local information
    bool isBooleanValue(bool useAnnotation) const; ///< Does \b this Varnode hold a formal boolean value
    bool isZeroExtended(int4 baseSize) const;      ///< Is \b this zero extended from something of the given size
    bool copyShadow(const Varnode* op2) const;     ///< Are \b this and \b op2 copied from the same source?
    bool findSubpieceShadow(int4 leastByte, const Varnode* whole, int4 recurse) const;
    bool findPieceShadow(int4 leastByte, const Varnode* piece) const;
    bool partialCopyShadow(const Varnode* op2,
                           int4 relOff) const; ///< Is one of \b this or \b op2 a partial copy of the other?
    Datatype* getStructuredType(void) const;   ///< Get structure/array/union that \b this is a piece of
    void encode(Encoder& encoder) const;       ///< Encode a description of \b this to a stream
    static bool comparePointers(const Varnode* a, const Varnode* b) {
        return (*a < *b);
    } ///< Compare Varnodes as pointers
    static void printRaw(ostream& s, const Varnode* vn); ///< Print raw info about a Varnode to stream
};

/// \brief A container for Varnode objects from a specific function
///
/// The API allows the creation, deletion, search, and iteration of
/// Varnode objects from one function.  The class maintains two ordering
/// for efficiency:
///    - Sorting based on storage location (\b loc)
///    - Sorting based on point of definition (\b def)
/// The class maintains a \e last \e offset counter for allocation
/// temporary Varnode objects in the \e unique space. Constants are created
/// by passing a constant address to the create() method.
class VarnodeBank {
    AddrSpaceManager* manage;   ///< Underlying address space manager
    AddrSpace* uniq_space;      ///< Space to allocate unique varnodes from
    uintm uniqbase;             ///< Base for unique addresses
    uintm uniqid;               ///< Counter for generating unique offsets
    uint4 create_index;         ///< Number of varnodes created
    VarnodeLocSet loc_tree;     ///< Varnodes sorted by location then def
    VarnodeDefSet def_tree;     ///< Varnodes sorted by def then location
    mutable Varnode searchvn;   ///< Template varnode for searching trees
    Varnode* xref(Varnode* vn); ///< Insert a Varnode into the sorted lists
public:
    VarnodeBank(AddrSpaceManager* m); ///< Construct the container
    void clear(void);                 ///< Clear out all Varnodes and reset counters
    ~VarnodeBank(void) {
        clear();
    } ///< Destructor
    int4 numVarnodes(void) const {
        return loc_tree.size();
    } ///< Get number of Varnodes \b this contains
    Varnode* create(int4 s, const Address& m, Datatype* ct); ///< Create a \e free Varnode object
    Varnode* createDef(int4 s, const Address& m, Datatype* ct,
                       PcodeOp* op);             ///< Create a Varnode as the output of a PcodeOp
    Varnode* createUnique(int4 s, Datatype* ct); ///< Create a temporary varnode
    Varnode* createDefUnique(int4 s, Datatype* ct,
                             PcodeOp* op);        ///< Create a temporary Varnode as output of a PcodeOp
    void destroy(Varnode* vn);                    ///< Remove a Varnode from the container
    Varnode* setInput(Varnode* vn);               ///< Mark a Varnode as an input to the function
    Varnode* setDef(Varnode* vn, PcodeOp* op);    ///< Change Varnode to be defined by the given PcodeOp
    void makeFree(Varnode* vn);                   ///< Convert a Varnode to be \e free
    void replace(Varnode* oldvn, Varnode* newvn); ///< Replace every read of one Varnode with another
    Varnode* find(int4 s, const Address& loc, const Address& pc,
                  uintm uniq = ~((uintm)0)) const;        ///< Find a Varnode
    Varnode* findInput(int4 s, const Address& loc) const; ///< Find an input Varnode
    Varnode* findCoveredInput(int4 s,
                              const Address& loc) const;          ///< Find an input Varnode contained within this range
    Varnode* findCoveringInput(int4 s, const Address& loc) const; ///< Find an input Varnode covering a range
    bool hasInputIntersection(int4 s,
                              const Address& loc) const; ///< Check for input Varnode that overlaps the given range
    uint4 getCreateIndex(void) const {
        return create_index;
    } ///< Get the next creation index to be assigned
    /// Restores one stable local Varnode creation index while rebuilding a persisted graph.
    /// @param vn Newly created Varnode already inserted into this bank.
    /// @param restored_index Function-local creation ordinal recorded in the portable graph.
    /// @throws LowlevelError when the index cannot be incremented without overflowing the native counter.
    void restoreCreateIndex(Varnode* vn, uint4 restored_index) {
        if (vn == nullptr || restored_index == std::numeric_limits<uint4>::max())
            throw LowlevelError("Portable Varnode creation index is invalid");
        vn->create_index = restored_index;
        create_index = std::max(create_index, static_cast<uint4>(restored_index + 1U));
    }
    /// Restores the next function-local creation ordinal after all persisted Varnodes have been inserted.
    /// @param restored_counter Original counter, which must not precede any restored Varnode index.
    /// @throws LowlevelError when the counter would cause a duplicate creation ordinal.
    void restoreCreateCounter(uint4 restored_counter) {
        if (restored_counter < create_index)
            throw LowlevelError("Portable Varnode creation counter precedes a restored Varnode");
        create_index = restored_counter;
    }
    VarnodeLocSet::const_iterator beginLoc(void) const {
        return loc_tree.begin();
    } ///< Beginning of location list
    VarnodeLocSet::const_iterator endLoc(void) const {
        return loc_tree.end();
    } ///< End of location list
    VarnodeLocSet::const_iterator beginLoc(AddrSpace* spaceid) const;
    VarnodeLocSet::const_iterator endLoc(AddrSpace* spaceid) const;
    VarnodeLocSet::const_iterator beginLoc(const Address& addr) const;
    VarnodeLocSet::const_iterator endLoc(const Address& addr) const;
    VarnodeLocSet::const_iterator beginLoc(int4 s, const Address& addr) const;
    VarnodeLocSet::const_iterator endLoc(int4 s, const Address& addr) const;
    VarnodeLocSet::const_iterator beginLoc(int4 s, const Address& addr, uint4 fl) const;
    VarnodeLocSet::const_iterator endLoc(int4 s, const Address& addr, uint4 fl) const;
    VarnodeLocSet::const_iterator beginLoc(int4 s, const Address& addr, const Address& pc, uintm uniq) const;
    VarnodeLocSet::const_iterator endLoc(int4 s, const Address& addr, const Address& pc, uintm uniq) const;
    uint4 overlapLoc(VarnodeLocSet::const_iterator iter, vector<VarnodeLocSet::const_iterator>& bounds) const;
    VarnodeDefSet::const_iterator beginDef(void) const {
        return def_tree.begin();
    } ///< Beginning of Varnodes sorted by definition
    VarnodeDefSet::const_iterator endDef(void) const {
        return def_tree.end();
    } ///< End of Varnodes sorted by definition
    VarnodeDefSet::const_iterator beginDef(uint4 fl) const;
    VarnodeDefSet::const_iterator endDef(uint4 fl) const;
    VarnodeDefSet::const_iterator beginDef(uint4 fl, const Address& addr) const;
    VarnodeDefSet::const_iterator endDef(uint4 fl, const Address& addr) const;
#ifdef VARBANK_DEBUG
    void verifyIntegrity(void) const; ///< Verify the integrity of the container
#endif
};

bool contiguous_test(Varnode* vn1, Varnode* vn2); ///< Test if Varnodes are pieces of a whole
Varnode* findContiguousWhole(Funcdata& data, Varnode* vn1,
                             Varnode* vn2); ///< Retrieve the whole Varnode given pieces

/// In \b LOAD and \b STORE instructions, the particular address space being read/written is encoded
/// as a constant Varnode.  Internally, this constant is the actual pointer to the AddrSpace.
/// \return the AddrSpace pointer
inline AddrSpace* Varnode::getSpaceFromConst(void) const {
    return (AddrSpace*)(uintp)loc.getOffset();
}

// Converted declaration source: variable_interface.cppm

class Symbol;

extern AttributeId ATTRIB_CLASS;  ///< Marshaling attribute "class"
extern AttributeId ATTRIB_REPREF; ///< Marshaling attribute "repref"
extern AttributeId ATTRIB_SYMREF; ///< Marshaling attribute "symref"

extern ElementId ELEM_HIGH; ///< Marshaling element \<high>

class HighVariable;  ///< Forward declaration
class VariablePiece; ///< Forward declaration

/// \brief A collection of HighVariable objects that overlap
///
/// A HighVariable represents a variable or partial variable that is manipulated as a unit by the (de)compiler.
/// A formal Symbol may be manipulated using multiple HighVariables that in principal can overlap. For a set of
/// HighVariable objects that mutually overlap, a VariableGroup is a central access point for information about
/// the intersections.  The information is used in particular to extend HighVariable Cover objects to take into
/// account the intersections.
class VariableGroup {
    friend class VariablePiece;

    /// \brief Compare two VariablePiece pointers by offset then by size
    struct PieceCompareByOffset {
        bool operator()(const VariablePiece* a, const VariablePiece* b) const; ///< Comparison operator
    };

    set<VariablePiece*, PieceCompareByOffset> pieceSet; ///< The set of VariablePieces making up \b this group
    int4 size;                                          ///< Number of contiguous bytes covered by the whole group
    int4 symbolOffset;                                  ///< Byte offset of \b this group within its containing Symbol
public:
    VariableGroup(void) {
        size = 0;
        symbolOffset = 0;
    }
    bool empty(void) const {
        return pieceSet.empty();
    } ///< Return \b true if \b this group has no pieces
    void addPiece(VariablePiece* piece);    ///< Add a new piece to \b this group
    void adjustOffsets(int4 amt);           ///< Adjust offset for every piece by the given amount
    void removePiece(VariablePiece* piece); ///< Remove a piece from \b this group
    int4 getSize(void) const {
        return size;
    } ///< Get the number of bytes \b this group covers
    void setSymbolOffset(int4 val) {
        symbolOffset = val;
    } ///< Cache the symbol offset for the group
    int4 getSymbolOffset(void) const {
        return symbolOffset;
    } ///< Get offset of \b this group within its Symbol
    void combineGroups(VariableGroup* op2); ///< Combine given VariableGroup into \b this
};

/// \brief Information about how a HighVariable fits into a larger group or Symbol
///
/// This is an extension to a HighVariable object that is assigned if the HighVariable is part of a
/// group of mutually overlapping HighVariables. It describes the overlaps and how they affect the HighVariable
/// Cover.
class VariablePiece {
    friend class VariableGroup;
    VariableGroup* group;                              ///< Group to which \b this piece belongs
    HighVariable* high;                                ///< HighVariable owning \b this piece
    int4 groupOffset;                                  ///< Byte offset of \b this piece within the group
    int4 size;                                         ///< Number of bytes in \b this piece
    mutable vector<const VariablePiece*> intersection; ///< List of VariablePieces \b this piece intersects with
    mutable Cover cover; ///< Extended cover for the piece, taking into account intersections
public:
    VariablePiece(HighVariable* h, int4 offset, HighVariable* grp = (HighVariable*)0);
    ~VariablePiece(void); ///< Destructor
    HighVariable* getHigh(void) const {
        return high;
    } ///< Get the HighVariable associate with \b this piece
    VariableGroup* getGroup(void) const {
        return group;
    } ///< Get the central group
    int4 getOffset(void) const {
        return groupOffset;
    } ///< Get the offset of \b this within its group
    int4 getSize(void) const {
        return size;
    } ///< Return the number of bytes in \b this piece.
    const Cover& getCover(void) const {
        return cover;
    } ///< Get the cover associated with \b this piece.
    int4 numIntersection(void) const {
        return intersection.size();
    } ///< Get number of pieces \b this intersects with
    const VariablePiece* getIntersection(int4 i) const {
        return intersection[i];
    } ///< Get i-th piece \b this intersects with
    void markIntersectionDirty(void) const;      ///< Mark all pieces as needing intersection recalculation
    void markExtendCoverDirty(void) const;       ///< Mark all intersecting pieces as having a dirty extended cover
    void updateIntersections(void) const;        ///< Calculate intersections with other pieces in the group
    void updateCover(void) const;                ///< Calculate extended cover based on intersections
    void transferGroup(VariableGroup* newGroup); ///< Transfer \b this piece to another VariableGroup
    void setHigh(HighVariable* newHigh) {
        high = newHigh;
    } ///< Move ownership of \b this to another HighVariable
    void mergeGroups(VariablePiece* op2, vector<HighVariable*>& mergePairs); ///< Combine two VariableGroups
};

class HighIntersectTest;

/// \brief A high-level variable modeled as a list of low-level variables, each written once
///
/// In the Static Single Assignment (SSA) representation of a function's data-flow, the Varnode
/// object represents a variable node. This is a \b low-level \b variable: it is written to
/// at most once, and there is 1 or more reads.  A \b high-level \b variable, in the source
/// language may be written to multiple times. We model this idea as a list of Varnode objects, where
/// a different Varnode holds the value of the variable for different parts of the code. The range(s)
/// of code for which a single Varnode holds the high-level variable's value is the \b cover or \b range
/// of that Varnode and is modeled by the class Cover.  Within a high-level variable, HighVariable,
/// the covers of member Varnode objects should not intersect, as that represents the variable holding
/// two or more different values at the same place in the code. The HighVariable inherits a cover
/// which is the union of the covers of its Varnodes.
class HighVariable {
    friend class Funcdata;
public:
    /// \brief Dirtiness flags for a HighVariable
    ///
    /// The HighVariable inherits its Cover, its data-type, and other boolean properties from its Varnodes.
    /// The object holds these explicitly, but the values may become stale as the data-flow transforms.
    /// So we keep track of when these inherited values are \e dirty
    enum {
        flagsdirty = 1,          ///< Boolean properties for the HighVariable are dirty
        namerepdirty = 2,        ///< The name representative for the HighVariable is dirty
        typedirty = 4,           ///< The data-type for the HighVariable is dirty
        coverdirty = 8,          ///< The cover for the HighVariable is dirty
        symboldirty = 0x10,      ///< The symbol attachment is dirty
        copy_in1 = 0x20,         ///< There exists at least 1 COPY into \b this HighVariable from other HighVariables
        copy_in2 = 0x40,         ///< There exists at least 2 COPYs into \b this HighVariable from other HighVariables
        type_finalized = 0x80,   ///< Set if a final data-type is locked in and dirtying is disabled
        unmerged = 0x100,        ///< Set if part of a multi-entry Symbol but did not get merged with other SymbolEntrys
        intersectdirty = 0x200,  ///< Set if intersections with other HighVariables needs to be recomputed
        extendcoverdirty = 0x400 ///< Set if extended cover needs to be recomputed
    };

private:
    friend class Varnode;
    friend class Merge;
    friend class VariablePiece;
    friend class HighIntersectTest;
    vector<Varnode*> inst;               ///< The member Varnode objects making up \b this HighVariable
    int4 numMergeClasses;                ///< Number of different speculative merge classes in \b this
    mutable uint4 highflags;             ///< Dirtiness flags
    mutable uint4 flags;                 ///< Boolean properties inherited from Varnode members
    mutable Datatype* type;              ///< The data-type for \b this
    mutable Varnode* nameRepresentative; ///< The storage location used to generate a Symbol name
    mutable Cover internalCover;         ///< The ranges of code addresses covered by this HighVariable
    mutable VariablePiece* piece;        ///< Additional info about intersections with other pieces (if non-null)
    mutable Symbol* symbol;              ///< The Symbol \b this HighVariable is tied to
    mutable int4 symboloffset;           ///< -1=perfect symbol match >=0, offset
    int4 instanceIndex(const Varnode* vn) const; ///< Find the index of a specific Varnode member
    void updateFlags(void) const;                ///< (Re)derive boolean properties of \b this from the member Varnodes
    void updateInternalCover(void) const;        ///< (Re)derive the internal cover of \b this from the member Varnodes
    void updateCover(void) const;  ///< (Re)derive the external cover of \b this, as a union of internal covers
    void updateType(void) const;   ///< (Re)derive the data-type for \b this from the member Varnodes
    void updateSymbol(void) const; ///< (Re)derive the Symbol and offset for \b this from member Varnodes
    void setCopyIn1(void) const {
        highflags |= copy_in1;
    } ///< Mark the existence of one COPY into \b this
    void setCopyIn2(void) const {
        highflags |= copy_in2;
    } ///< Mark the existence of two COPYs into \b this
    void clearCopyIns(void) const {
        highflags &= ~(copy_in1 | copy_in2);
    } ///< Clear marks indicating COPYs into \b this
    bool hasCopyIn1(void) const {
        return ((highflags & copy_in1) != 0);
    } ///< Is there at least one COPY into \b this
    bool hasCopyIn2(void) const {
        return ((highflags & copy_in2) != 0);
    } ///< Is there at least two COPYs into \b this
    void remove(Varnode* vn);                                  ///< Remove a member Varnode from \b this
    void insert(Varnode* newvn, int2 mergeGroup);              ///< Directly insert a Varnode into \b this
    void mergeInternal(HighVariable* tv2, bool isspeculative); ///< Merge another HighVariable into \b this
    void merge(HighVariable* tv2, HighIntersectTest* testCache,
               bool isspeculative);    ///< Merge with another HighVariable taking into account groups
    void setSymbol(Varnode* vn) const; ///< Update Symbol information for \b this from the given member Varnode
    void setSymbolReference(Symbol* sym, int4 off); ///< Attach a reference to a Symbol to \b this
    void transferPiece(HighVariable* tv2);          ///< Transfer ownership of another's VariablePiece to \b this
    void flagsDirty(void) const {
        highflags |= flagsdirty | namerepdirty;
    } ///< Mark the boolean properties as \e dirty
    void coverDirty(void) const; ///< Mark the cover as \e dirty
    void typeDirty(void) const {
        highflags |= typedirty;
    } ///< Mark the data-type as \e dirty
    void symbolDirty(void) const {
        highflags |= symboldirty;
    } ///< Mark the symbol as \e dirty
    void setUnmerged(void) const {
        highflags |= unmerged;
    } ///< Mark \b this as having merge problems
    bool isCoverDirty(void) const; ///< Is the cover returned by getCover() up-to-date
    void stripType(void) const;    ///< Take the stripped form of the current data-type.
public:
    HighVariable(Varnode* vn); ///< Construct a HighVariable with a single member Varnode
    ~HighVariable(void);       ///< Destructor
    Datatype* getType(void) const {
        updateType();
        return type;
    } ///< Get the data-type
    const Cover& getCover(void) const; ///< Get cover data for \b this variable
    Symbol* getSymbol(void) const {
        updateSymbol();
        return symbol;
    } ///< Get the Symbol associated with \b this or null
    SymbolEntry* getSymbolEntry(void) const; /// Get the SymbolEntry mapping to \b this or null
    int4 getSymbolOffset(void) const {
        return symboloffset;
    } ///< Get the Symbol offset associated with \b this
    int4 numInstances(void) const {
        return inst.size();
    } ///< Get the number of member Varnodes \b this has
    Varnode* getInstance(int4 i) const {
        return inst[i];
    } ///< Get the i-th member Varnode
    void finalizeDatatype(TypeFactory* typeFactory); ///< Set a final data-type matching the associated Symbol
    void groupWith(int4 off,
                   HighVariable* hi2);     ///< Put \b this and another HighVariable in the same intersection group
    void establishGroupSymbolOffset(void); ///< Transfer \b symbol offset of \b this to the VariableGroup

    /// \brief Print details of the cover for \b this (for debug purposes)
    ///
    /// \param s is the output stream
    void printCover(ostream& s) const {
        if ((highflags & HighVariable::coverdirty) == 0)
            internalCover.print(s);
        else
            s << "Cover dirty";
    }

    void printInfo(ostream& s) const;           ///< Print information about \b this HighVariable to stream
    bool hasName(void) const;                   ///< Check if \b this HighVariable can be named
    Varnode* getTiedVarnode(void) const;        ///< Find the first address tied member Varnode
    Varnode* getInputVarnode(void) const;       ///< Find (the) input member Varnode
    Varnode* getTypeRepresentative(void) const; ///< Get a member Varnode with the strongest data-type
    Varnode*
    getNameRepresentative(void) const; ///< Get a member Varnode that dictates the naming of \b this HighVariable
    int4 getNumMergeClasses(void) const {
        return numMergeClasses;
    } ///< Get the number of speculative merges for \b this
    bool isMapped(void) const {
        updateFlags();
        return ((flags & Varnode::mapped) != 0);
    } ///< Return \b true if \b this is mapped
    bool isPersist(void) const {
        updateFlags();
        return ((flags & Varnode::persist) != 0);
    } ///< Return \b true if \b this is a global variable
    bool isAddrTied(void) const {
        updateFlags();
        return ((flags & Varnode::addrtied) != 0);
    } ///< Return \b true if \b this is \e address \e ties
    bool isInput(void) const {
        updateFlags();
        return ((flags & Varnode::input) != 0);
    } ///< Return \b true if \b this is an input variable
    bool isImplied(void) const {
        updateFlags();
        return ((flags & Varnode::implied) != 0);
    } ///< Return \b true if \b this is an implied variable
    bool isSpacebase(void) const {
        updateFlags();
        return ((flags & Varnode::spacebase) != 0);
    } ///< Return \b true if \b this is a \e spacebase
    bool isConstant(void) const {
        updateFlags();
        return ((flags & Varnode::constant) != 0);
    } ///< Return \b true if \b this is a constant
    bool isUnaffected(void) const {
        updateFlags();
        return ((flags & Varnode::unaffected) != 0);
    } ///< Return \b true if \b this is an \e unaffected register
    bool isExtraOut(void) const {
        updateFlags();
        return ((flags & (Varnode::indirect_creation | Varnode::addrtied)) == Varnode::indirect_creation);
    } ///< Return \b true if \b this is an extra output
    bool isProtoPartial(void) const {
        updateFlags();
        return ((flags & Varnode::proto_partial) != 0);
    } ///< Return \b true if \b this is a piece concatenated into a larger whole
    void setMark(void) const {
        flags |= Varnode::mark;
    } ///< Set the mark on this variable
    void clearMark(void) const {
        flags &= ~Varnode::mark;
    } ///< Clear the mark on this variable
    bool isMark(void) const {
        return ((flags & Varnode::mark) != 0);
    } ///< Return \b true if \b this is marked
    bool isUnmerged(void) const {
        return ((highflags & unmerged) != 0);
    } ///< Return \b true if \b this has merge problems
    /// Reports whether this HighVariable's type was finalized by native type recovery.
    /// @return True when ordinary dirtying no longer replaces its final datatype.
    bool isTypeFinalized(void) const {
        return ((highflags & type_finalized) != 0);
    }
    bool isSameGroup(const HighVariable* op2) const; ///< Is \b this part of the same VariableGroup as \b op2

    /// \brief Determine if \b this HighVariable has an associated cover.
    ///
    /// Constant and annotation variables do not have a cover
    /// \return \b true if \b this has a cover
    bool hasCover(void) const {
        updateFlags();
        return ((flags & (Varnode::constant | Varnode::annotation | Varnode::insert)) == Varnode::insert);
    }

    bool isUnattached(void) const {
        return inst.empty();
    } ///< Return \b true if \b this has no member Varnode
    bool isTypeLock(void) const {
        updateType();
        return ((flags & Varnode::typelock) != 0);
    } ///< Return \b true if \b this is \e typelocked
    bool isNameLock(void) const {
        updateFlags();
        return ((flags & Varnode::namelock) != 0);
    } ///< Return \b true if \b this is \e namelocked
    void encode(Encoder& encoder) const; ///< Encode \b this variable to stream as a \<high> element
#ifdef MERGEMULTI_DEBUG
    void verifyCover(void) const;
#endif
    //  Varnode *findGlobalRep(void) const;
    static bool compareName(Varnode* vn1, Varnode* vn2);            ///< Determine which given Varnode is most nameable
    static bool compareJustLoc(const Varnode* a, const Varnode* b); ///< Compare based on storage location
    static int4 markExpression(Varnode* vn,
                               vector<HighVariable*>& highList); ///< Mark and collect variables in expression
};

/// \brief A record for caching a Cover intersection test between two HighVariable objects
///
/// This is just a pair of HighVariable objects that can be used as a map key. The HighIntersectTest
/// class uses it to cache intersection test results between the two variables in a map.
class HighEdge {
    friend class HighIntersectTest;
    HighVariable* a; ///< First HighVariable of the pair
    HighVariable* b; ///< Second HighVariable of the pair
public:
    /// \brief Comparator
    bool operator<(const HighEdge& op2) const {
        if (a == op2.a)
            return (b < op2.b);
        return (a < op2.a);
    }
    HighEdge(HighVariable* c, HighVariable* d) {
        a = c;
        b = d;
    } ///< Constructor
};

/// \brief A cache of Cover intersection tests for HighVariables
///
/// An test is performed by calling the intersect() method, which returns the result of a full
/// Cover intersection test, taking into account, overlapping pieces, shadow Varnodes etc. The
/// results of the test are cached in \b this object, so repeated calls do not need to perform the
/// full calculation.  The cache examines HighVariable dirtiness flags to determine if its Cover
/// and cached tests are stale.  The Cover can be externally updated, without performing a test,
/// and still keeping the cached tests accurate, by calling the updateHigh() method.  If two HighVariables
/// to be merged, the cached tests can be updated by calling moveIntersectTest() before merging.
class HighIntersectTest {
    PcodeOpSet& affectingOps;        ///< PcodeOps that may indirectly affect the intersection test
    map<HighEdge, bool> highedgemap; ///< A cache of intersection tests, sorted by HighVariable pair
    static void gatherBlockVarnodes(HighVariable* a, int4 blk, const Cover& cover, vector<Varnode*>& res);
    static bool testBlockIntersection(HighVariable* a, int4 blk, const Cover& cover, int4 relOff,
                                      const vector<Varnode*>& blist);
    bool blockIntersection(HighVariable* a, HighVariable* b, int4 blk);
    void purgeHigh(HighVariable* high); ///< Remove cached intersection tests for a given HighVariable
    bool testUntiedCallIntersection(HighVariable* tied, HighVariable* untied);

public:
    HighIntersectTest(PcodeOpSet& cCover) : affectingOps(cCover) {} ///< Constructor
    void moveIntersectTests(HighVariable* high1, HighVariable* high2);
    bool updateHigh(HighVariable* a); ///< Make sure given HighVariable's Cover is up-to-date
    bool intersection(HighVariable* a, HighVariable* b);
    void clear(void) {
        highedgemap.clear();
    } ///< Clear any cached tests
};

/// The internal cover is marked as dirty. If \b this is a piece of a VariableGroup, it and all the other
/// HighVariables it intersects with are marked as having a dirty extended cover.
inline void HighVariable::coverDirty(void) const {
    highflags |= coverdirty;
    if (piece != (VariablePiece*)0)
        piece->markExtendCoverDirty();
}

/// The cover could either by the internal one or the extended one if \b this is part of a Variable Group.
/// \return \b true if the cover needs to be recomputed.
inline bool HighVariable::isCoverDirty(void) const {
    return ((highflags & (coverdirty | extendcoverdirty)) != 0);
}

/// The returns the internal cover unless \b this is part of a VariableGroup, in which case the
/// extended cover is returned.
/// \return the cover associated with \b this variable
inline const Cover& HighVariable::getCover(void) const {
    if (piece == (VariablePiece*)0)
        return internalCover;
    return piece->getCover();
}

/// Test if the two HighVariables should be pieces of the same symbol.
/// \param op2 is the other HighVariable to compare with \b this
/// \return \b true if they share the same underlying VariableGroup
inline bool HighVariable::isSameGroup(const HighVariable* op2) const {
    if (piece == (VariablePiece*)0 || op2->piece == (VariablePiece*)0)
        return false;
    return piece->getGroup() == op2->piece->getGroup();
}

// Converted declaration source: database_interface.cppm

class Architecture;
class Funcdata;
class Scope;
class MapEntry;
class Database;
class Symbol;
class PrintLanguage;

extern AttributeId ATTRIB_CAT;           ///< Marshaling attribute "cat"
extern AttributeId ATTRIB_FIELD;         ///< Marshaling attribute "field"
extern AttributeId ATTRIB_MERGE;         ///< Marshaling attribute "merge"
extern AttributeId ATTRIB_SCOPEIDBYNAME; ///< Marshaling attribute "scopeidbyname"
extern AttributeId ATTRIB_VOLATILE;      ///< Marshaling attribute "volatile"

extern ElementId ELEM_COLLISION;            ///< Marshaling element \<collision>
extern ElementId ELEM_DB;                   ///< Marshaling element \<db>
extern ElementId ELEM_EQUATESYMBOL;         ///< Marshaling element \<equatesymbol>
extern ElementId ELEM_EXTERNREFSYMBOL;      ///< Marshaling element \<externrefsymbol>
extern ElementId ELEM_FACETSYMBOL;          ///< Marshaling element \<facetsymbol>
extern ElementId ELEM_FUNCTIONSHELL;        ///< Marshaling element \<functionshell>
extern ElementId ELEM_HASH;                 ///< Marshaling element \<hash>
extern ElementId ELEM_HOLE;                 ///< Marshaling element \<hole>
extern ElementId ELEM_LABELSYM;             ///< Marshaling element \<labelsym>
extern ElementId ELEM_MAPSYM;               ///< Marshaling element \<mapsym>
extern ElementId ELEM_PARENT;               ///< Marshaling element \<parent>
extern ElementId ELEM_PROPERTY_CHANGEPOINT; ///< Marshaling element \<property_changepoint>
extern ElementId ELEM_RANGEEQUALSSYMBOLS;   ///< Marshaling element \<rangeequalssymbols>
extern ElementId ELEM_SCOPE;                ///< Marshaling element \<scope>
extern ElementId ELEM_SYMBOLLIST;           ///< Marshaling element \<symbollist>

/// \brief A helper class for storing MapEntry objects in an interval map
class SymbolRange {
public:
    uintb first;     ///< Starting offset of range covered by the MapEntry
    uintb last;      ///< Last offset of range
    MapEntry* entry; ///< Pointer to the MapEntry
    /// \brief Class for sub-sorting different SymbolEntry objects at the same address
    ///
    /// This is built from the SymbolEntry \b uselimit object
    /// Relevant portions of an Address object or pulled out for smaller storage and quick comparisons.
    class EntrySubsort {
        friend class SymbolRange;
        int4 useindex;   ///< Index of the sub-sorting address space
        uintb useoffset; ///< Offset into the sub-sorting address space
    public:
        EntrySubsort(const Address& addr) {
            useindex = addr.getSpace()->getIndex();
            useoffset = addr.getOffset();
        } ///< Construct given a sub-sorting address
        EntrySubsort(void) {
            useindex = 0;
            useoffset = 0;
        } ///< Construct earliest possible sub-sort

        /// \brief Given a boolean value, construct the earliest/latest possible sub-sort
        ///
        /// \param val is \b true for the latest and \b false for the earliest possible sub-sort
        EntrySubsort(bool val) {
            if (val) {
                useindex = 0xffff;
            } // Greater than any real values
            else {
                useindex = 0;
                useoffset = 0;
            } // Less than any real values
        }
        /// \brief Copy constructor
        EntrySubsort(const EntrySubsort& op2) {
            useindex = op2.useindex;
            useoffset = op2.useoffset;
        }
        /// \brief Compare \b this with another sub-sort
        bool operator<(const EntrySubsort& op2) {
            if (useindex != op2.useindex)
                return (useindex < op2.useindex);
            return (useoffset < op2.useoffset);
        }
    };

    typedef uintb linetype;           ///< The linear element for a rangemap of SymbolEntry
    typedef EntrySubsort subsorttype; ///< The sub-sort object for a rangemap
    typedef MapEntry* inittype;       ///< Initialization data for a SymbolEntry in a rangemap

    SymbolRange(MapEntry* e, uintb f, uintb l) {
        entry = e;
        first = f;
        last = l;
    } ///< Constructor
    uintb getFirst(void) const {
        return first;
    } ///< Get the first offset of \b this storage location
    uintb getLast(void) const {
        return last;
    } ///< Get the last offset of \b this storage location
    subsorttype getSubsort(void) const;
};

/// \brief A storage location for a particular Symbol
///
/// Storage can be a fixed Address or a dynamically located Varnode representing the Symbol.
/// Storage may get recycled for different Symbols at different points in the code. The \b uselimit object
/// defines the range of instruction addresses over which a particular SymbolEntry does
/// represent a Symbol, with the convention that an empty \b uselimit indicates the storage
/// holds the Symbol across \e all code.
class SymbolEntry {
    friend class Scope;
    friend class ScopeInternal;
    /// \brief The type (derived class) of SymbolEntry
protected:
    enum {
        map_entry = 0,      ///< Is a MapEntry
        conflict_entry = 1, ///< Is a MapEntryConflict
        dynamic_entry = 2   ///< Is a DynamicEntry
    };
    Symbol* symbol;     ///< Symbol object being mapped
    RangeList uselimit; ///< Code address ranges where this storage is valid
    uint4 extraflags;   ///< Varnode flags specific to this storage location
    int4 offset;        ///< Offset into the Symbol that \b this covers
    int4 size;          ///< Number of bytes consumed by \b this (piece of the) storage
    uint2 entrytype;    ///< Type of SymbolEntry
    bool is_piece;      ///< Is \b this a piece of the whole symbol
public:
    SymbolEntry(Symbol* sym); ///< Construct an uninitialized SymbolEntry
    SymbolEntry(Symbol* sym, uint4 exflags, int4 sz, int4 off, const RangeList& use); ///< Constructor
    virtual ~SymbolEntry(void) {}
    bool isPiece(void) const {
        return is_piece;
    } ///< Is \b this a proper piece of the whole Symbol
    bool isDynamic(void) const {
        return (entrytype == dynamic_entry);
    } ///< Is \b storage \e dynamic
    bool isConflict(void) const {
        return (entrytype == conflict_entry);
    } ///< Does storage have potential Symbol conflicts

    /// \brief  Get the data-type associated with (a piece of) \b this
    ///
    /// Return the data-type that matches the given size and address within \b this storage.
    /// NULL is returned if there is no valid sub-type matching the size.
    /// \param addr is the given address
    /// \param sz is the given size (in bytes)
    /// \return the matching data-type or NULL
    virtual Datatype* getSizedType(const Address& addr, int4 sz) const = 0;
    virtual void printEntry(ostream& s) const = 0;   ///< Print a one-line description of \b this to a debug stream
    virtual void encode(Encoder& encoder) const = 0; ///< Encode storage element internal to \<mapsym>
    virtual void decode(Decoder& decoder) = 0;       ///< Decode storage element internal to \<mapsym>
    uint4 getAllFlags(void) const;                   ///< Get all Varnode flags for \b this storage
    int4 getOffset(void) const {
        return offset;
    } ///< Get offset of \b this within the Symbol
    Symbol* getSymbol(void) const {
        return symbol;
    } ///< Get the Symbol associated with \b this
    int4 getSize(void) const {
        return size;
    } ///< Get the number of bytes consumed by \b this storage
    bool inUse(const Address& usepoint) const; ///< Is \b this storage valid for the given code address
    const RangeList& getUseLimit(void) const {
        return uselimit;
    } ///< Get the set of valid code addresses for \b this storage
    Address getFirstUseAddress(void) const; ///< Get the first code address where \b this storage is valid
    void setUseLimit(const RangeList& uselim) {
        uselimit = uselim;
    } ///< Set the range of code addresses where \b this is valid
    bool isAddrTied(void) const;        ///< Is \b this storage address tied
    bool updateType(Varnode* vn) const; ///< Update a Varnode data-type from \b this
};
typedef rangemap<SymbolRange> EntryMap; ///< A rangemap of MapEntry

/// \brief A mapping from a Symbol to storage Address
///
/// This object holds a (starting) Address of the Symbol and can be integrated into an EntryMap.
/// A single Symbol split across multiple storage locations is supported by the \b offset and \b size fields.
class MapEntry : public SymbolEntry {
    friend class Scope;
    friend class ScopeInternal;

protected:
    Address addr;                            ///< Starting address of the storage location
    list<SymbolRange>::iterator mapIterator; ///< Position within container
public:
    MapEntry(Symbol* sym, uint4 exflags, const Address& ad, int4 sz, int4 off,
             const RangeList& use);             ///< Constructor
    MapEntry(Symbol* sym) : SymbolEntry(sym) {} ///< Construct and uninitialized MapEntry for use with decode()
    virtual Datatype* getSizedType(const Address& addr, int4 sz) const;
    virtual void printEntry(ostream& s) const;
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
    uintb getFirst(void) const {
        return addr.getOffset();
    } ///< Get the first offset of \b this storage location
    uintb getLast(void) const {
        return (addr.getOffset() + size - 1);
    } ///< Get the last offset of \b this storage location
    const Address& getAddr(void) const {
        return addr;
    } ///< Get the starting address of \b this storage
};

/// \brief A mapping from Symbol to Address when there are conflicting uses of the Address
///
/// If storage is (potentially) used by other Symbols at the same code point (\b uselimit),
/// the Varnode is mapped using \b this, which allows potential deconfliction later,
/// by converting to a DynamicEntry.
class MapEntryConflict : public MapEntry {
    uintm uniq; ///< Unique id of PcodeOp defining mapped Varnode
public:
    MapEntryConflict(Symbol* sym, Varnode* vn); ///< Constructor
    uintm getUnique(void) const {
        return uniq;
    } ///< Get id of PcodeOp defining the conflicting Varnode
    virtual void printEntry(ostream& s) const;
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
};

/// \brief A mapping from a Symbol to a specific Varnode
///
/// For a constant or temporary register that is not strongly linked to a particular storage address,
/// \b this allows a representative Varnode to be discovered dynamically.
/// Storage for the Symbol is tied to the particular Varnode and p-code operator using the value.
class DynamicEntry : public SymbolEntry {
    friend class Scope;
    friend class ScopeInternal;
    uint8 hash;                                ///< A dynamic storage address
    list<DynamicEntry*>::iterator dynIterator; ///< Position within container
public:
    DynamicEntry(Symbol* sym, uint4 exfl, uint8 h, int4 off, int4 sz, const RangeList& rnglist); ///< Constructor
    DynamicEntry(Symbol* sym) : SymbolEntry(sym) {
        hash = 0;
        entrytype = dynamic_entry;
    } ///< Constructor for use with decode()
    virtual Datatype* getSizedType(const Address& addr, int4 sz) const;
    virtual void printEntry(ostream& s) const;
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
    uint8 getHash(void) const {
        return hash;
    } ///< Get the hash used to identify \b this storage
};

/// \brief The base class for a symbol in a symbol table or scope
///
/// At its most basic, a Symbol is a \b name and a \b data-type.
/// Practically a Symbol knows what Scope its in, how it should be
/// displayed, and the symbols \e category. A category is a subset
/// of symbols that are stored together for quick access.
class Symbol {
    friend class Scope;
    friend class ScopeInternal;
    friend class SymbolCompareName;

protected:
    Scope* scope;                     ///< The scope that owns this symbol
    string name;                      ///< The local name of the symbol
    string displayName;               ///< Name to use when displaying symbol in output
    Datatype* type;                   ///< The symbol's data-type
    uint4 nameDedup;                  ///< id to distinguish symbols with the same name
    uint4 flags;                      ///< Varnode-like properties of the symbol
                                      // only typelock,namelock,readonly,externref
                                      // addrtied, persist inherited from scope
    uint4 dispflags;                  ///< Flags affecting the display of this symbol
    int2 category;                    ///< Special category (\b function_parameter, \b equate, etc.)
    uint2 catindex;                   ///< Index within category
    uint8 symbolId;                   ///< Unique id, 0=unassigned
    vector<SymbolEntry*> mapentry;    ///< List of storage locations labeled with \b this Symbol
    mutable const Scope* depthScope;  ///< Scope associated with current depth resolution
    mutable int4 depthResolution;     ///< Number of namespace elements required to resolve symbol in current scope
    uint4 wholeCount;                 ///< Number of SymbolEntries that map to the whole Symbol
    bool stringData{};                ///< Provider confirms this mapped global represents a string object
    virtual ~Symbol(void);            ///< Destructor
    void setDisplayFormat(uint4 val); ///< Set the display format for \b this Symbol
    void checkSizeTypeLock(void);     ///< Calculate if \b size_typelock property is on
    void setThisPointer(bool val);    ///< Toggle whether \b this is the "this" pointer for a class method
public:
    /// \brief Possible display (dispflag) properties for a Symbol
    enum {
        force_hex = 1,       ///< Force hexadecimal printing of constant symbol
        force_dec = 2,       ///< Force decimal printing of constant symbol
        force_oct = 3,       ///< Force octal printing of constant symbol
        force_bin = 4,       ///< Force binary printing of constant symbol
        force_char = 5,      ///< Force integer to be printed as a character constant
        size_typelock = 8,   ///< Only the size of the symbol is typelocked
        isolate = 16,        ///< Symbol should not speculatively merge automatically
        merge_problems = 32, ///< Set if some SymbolEntrys did not get merged
        is_this_ptr = 64     ///< We are the "this" symbol for a class method
    };

    /// \brief The possible specialize Symbol \e categories
    enum {
        no_category = -1,       ///< Symbol is not in a special category
        function_parameter = 0, ///< The Symbol is a parameter to a function
        equate = 1,             ///< The Symbol holds \e equate information about a constant
        union_facet = 2,        ///< Symbol holding read or write facing union field information
        fake_input = 3          ///< Temporary placeholder for an input symbol prior to formalizing parameters
    };

    Symbol(Scope* sc, const string& nm, Datatype* ct); ///< Construct given a name and data-type
    Symbol(Scope* sc);                                 ///< Construct for use with decode()
    const string& getName(void) const {
        return name;
    } ///< Get the local name of the symbol
    const string& getDisplayName(void) const {
        return displayName;
    } ///< Get the name to display in output
    Datatype* getType(void) const {
        return type;
    } ///< Get the data-type
    uint8 getId(void) const {
        return symbolId;
    } ///< Get a unique id for the symbol
    /// Apply externally supplied local naming, typing, and optional stable
    /// identity after symbol recovery.
    ///
    /// A non-zero provider id replaces the generated native id. A zero id
    /// leaves an existing native identity unchanged.
    void setProviderInfo(const string& nm, Datatype* ct, uint8 providerId = 0);
    uint4 getFlags(void) const {
        return flags;
    } ///< Get the boolean properties of the Symbol
    uint4 getDisplayFormat(void) const {
        return (dispflags & 7);
    } ///< Get the format to display the Symbol in
    int2 getCategory(void) const {
        return category;
    } ///< Get the Symbol category
    uint2 getCategoryIndex(void) const {
        return catindex;
    } ///< Get the position of the Symbol within its category
    bool isTypeLocked(void) const {
        return ((flags & Varnode::typelock) != 0);
    } ///< Is the Symbol type-locked
    bool isNameLocked(void) const {
        return ((flags & Varnode::namelock) != 0);
    } ///< Is the Symbol name-locked
    bool isSizeTypeLocked(void) const {
        return ((dispflags & size_typelock) != 0);
    } ///< Is the Symbol size type-locked
    bool isVolatile(void) const {
        return ((flags & Varnode::volatil) != 0);
    } ///< Is the Symbol volatile
    bool isStringData(void) const {
        return stringData;
    } ///< Was this global explicitly identified as a string data object by its provider
    void setStringData(bool val) {
        stringData = val;
    } ///< Records whether this mapped global represents a provider-confirmed string object
    bool isThisPointer(void) const {
        return ((dispflags & is_this_ptr) != 0);
    } ///< Is \b this the "this" pointer
    bool isIndirectStorage(void) const {
        return ((flags & Varnode::indirectstorage) != 0);
    } ///< Is storage really a pointer to the true Symbol
    bool isHiddenReturn(void) const {
        return ((flags & Varnode::hiddenretparm) != 0);
    } ///< Is this a reference to the function return value
    /// Returns whether this symbol has the generated undefined-name pattern.
    bool isNameUndefined(void) const {
        return (name.size() == 15) && (name.compare(0, 7, "$$undef") == 0);
    }
    bool isMultiEntry(void) const {
        return (wholeCount > 1);
    } ///< Does \b this have more than one \e entire mapping
    bool hasMergeProblems(void) const {
        return ((dispflags & merge_problems) != 0);
    } ///< Were some SymbolEntrys not merged
    void setMergeProblems(void) {
        dispflags |= merge_problems;
    } ///< Mark that some SymbolEntrys could not be merged
    bool isIsolated(void) const {
        return ((dispflags & isolate) != 0);
    } ///< Return \b true if \b this is isolated from speculative merging
    void setIsolated(bool val); ///< Set whether \b this Symbol should be speculatively merged
    Scope* getScope(void) const {
        return scope;
    } ///< Get the scope owning \b this Symbol
    SymbolEntry* getFirstWholeMap(void) const; ///< Get the first entire mapping of the symbol
    MapEntry*
    getMapEntry(const Address& addr) const; ///< Get first mapping of the symbol that contains the given Address
    int4 numEntries(void) const {
        return mapentry.size();
    } ///< Return the number of SymbolEntrys
    SymbolEntry* getMapEntry(int4 i) const {
        return &(*mapentry[i]);
    } ///< Return the i-th SymbolEntry for \b this Symbol
    int4 getMapEntryPosition(
        const SymbolEntry* entry) const; ///< Position of given SymbolEntry within \b this multi-entry Symbol
    int4
    getResolutionDepth(const Scope* useScope) const; ///< Get number of scope names needed to resolve \b this symbol
    void encodeHeader(Encoder& encoder) const;       ///< Encode basic Symbol properties as attributes
    void decodeHeader(Decoder& decoder);             ///< Decode basic Symbol properties from a \<symbol> element
    void encodeBody(Encoder& encoder) const;         ///< Encode details of the Symbol to a stream
    void decodeBody(Decoder& decoder);               ///< Decode details of the Symbol from a \<symbol> element
    virtual void encode(Encoder& encoder) const;     ///< Encode \b this Symbol to a stream
    virtual void decode(Decoder& decoder);           ///< Decode \b this Symbol from a stream
    virtual int4 getBytesConsumed(void) const;       ///< Get number of bytes consumed within the address->symbol map
    static uint8 ID_BASE;                            ///< Base of internal ID's
};

/// Force a specific display format for constant symbols
/// \param val is the format:  force_hex, force_dec, force_oct, etc.
inline void Symbol::setDisplayFormat(uint4 val) {
    dispflags &= 0xfffffff8;
    dispflags |= val;
}

/// Retrieve the (union of) Varnode flags specific to the Symbol and specific to \b this storage.
/// \return all Varnode flags that apply
inline uint4 SymbolEntry::getAllFlags(void) const {
    return extraflags | symbol->getFlags();
}

inline bool SymbolEntry::isAddrTied(void) const {
    return ((symbol->getFlags() & Varnode::addrtied) != 0);
}

/// \brief A Symbol representing an executable function
///
/// This Symbol owns the Funcdata object for the function it represents. The formal
/// Symbol is thus associated with all the meta-data about the function.
class FunctionSymbol : public Symbol {
    Funcdata* fd;     ///< The underlying meta-data object for the function
    int4 consumeSize; ///< Minimum number of bytes to consume with the start address
    virtual ~FunctionSymbol(void);
    void buildType(void); ///< Build the data-type associated with \b this Symbol
public:
    FunctionSymbol(Scope* sc, const string& nm, int4 size); ///< Construct given the name
    FunctionSymbol(Scope* sc, int4 size);                   ///< Constructor for use with decode
    Funcdata* getFunction(void);                            ///< Get the underlying Funcdata object
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
    virtual int4 getBytesConsumed(void) const {
        return consumeSize;
    }
};

/// \brief A Symbol that holds \b equate information for a constant
///
/// This is a symbol that labels a constant. It can either replace the
/// constant's token with the symbol name, or it can force a conversion in
/// the emitted format of the constant.
class EquateSymbol : public Symbol {
    uintb value; ///< Value of the constant being equated
public:
    EquateSymbol(Scope* sc, const string& nm, uint4 format, uintb val); ///< Constructor
    EquateSymbol(Scope* sc) : Symbol(sc) {
        value = 0;
        category = equate;
    } ///< Constructor for use with decode
    uintb getValue(void) const {
        return value;
    } ///< Get the constant value
    bool isValueClose(uintb op2Value, int4 size) const; ///< Is the given value similar to \b this equate
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
};

/// \brief A Symbol that forces a particular \e union field at a particular point in the body of a function
///
/// This is an internal Symbol that users can create if they want to force a particular interpretation of a
/// a \e union data-type.  It attaches to data-flow via the DynamicHash mechanism, which also allows it to attach
/// to a specific read or write of the target Varnode.  Different reads (or write) of the same Varnode can have
/// different symbols attached.  The Symbol's associated data-type will be the desired \e union to force.
class UnionFacetSymbol : public Symbol {
    int4 fieldNum;  ///< Particular field to associate with Symbol access
    bool addrBased; ///< Set to \b true if facet matches any PcodeOp at the address
public:
    UnionFacetSymbol(Scope* sc, const string& nm, Datatype* unionDt, int4 fldNum,
                     bool isAddr = false); ///< Constructor from components
    UnionFacetSymbol(Scope* sc) : Symbol(sc) {
        fieldNum = -1;
        category = union_facet;
        addrBased = false;
    } ///< Constructor for decode
    int4 getFieldNumber(void) const {
        return fieldNum;
    } ///< Get the particular field associate with \b this
    bool isAddrBased(void) const {
        return addrBased;
    } ///< Return \b true if facet matches any PcodeOp at the address
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
};

/// \brief A Symbol that labels code internal to a function
class LabSymbol : public Symbol {
    void buildType(void); ///< Build placeholder data-type
public:
    LabSymbol(Scope* sc, const string& nm); ///< Construct given name
    LabSymbol(Scope* sc);                   ///< Constructor for use with decode
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
};

/// \brief A function Symbol referring to an external location
///
/// This Symbol is intended to label functions that have not been mapped directly into
/// the image being analyzed. It holds a level of indirection between the address the
/// image expects the symbol to be at and a \b placeholder address the system hangs
/// meta-data on.
class ExternRefSymbol : public Symbol {
    Address refaddr;          ///< The \e placeholder address for meta-data
    void buildNameType(void); ///< Create a name and data-type for the Symbol
    virtual ~ExternRefSymbol(void) {}

public:
    ExternRefSymbol(Scope* sc, const Address& ref, const string& nm); ///< Construct given a \e placeholder address
    ExternRefSymbol(Scope* sc) : Symbol(sc) {}                        ///< For use with decode
    const Address& getRefAddr(void) const {
        return refaddr;
    } ///< Return the \e placeholder address
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
};

/// \brief Comparator for sorting Symbol objects by name
class SymbolCompareName {
public:
    /// \brief Compare two Symbol pointers
    ///
    /// Compare based on name. Use the deduplication id on the symbols if necessary
    /// \param sym1 is the first Symbol
    /// \param sym2 is the second Symbol
    /// \return \b true if the first is ordered before the second
    bool operator()(const Symbol* sym1, const Symbol* sym2) const {
        int4 comp = sym1->name.compare(sym2->name);
        if (comp < 0)
            return true;
        if (comp > 0)
            return false;
        return (sym1->nameDedup < sym2->nameDedup);
    }
};
typedef set<Symbol*, SymbolCompareName> SymbolNameTree; ///< A set of Symbol objects sorted by name

/// \brief An iterator over SymbolEntry objects in multiple address spaces
///
/// Given an EntryMap (a rangemap of SymbolEntry objects in a single address space)
/// for each address space, iterator over all the SymbolEntry objects
class MapIterator {
    const vector<EntryMap*>* map;              ///< The list of EntryMaps, one per address space
    vector<EntryMap*>::const_iterator curmap;  ///< Current EntryMap being iterated
    list<SymbolRange>::const_iterator curiter; ///< Current SymbolEntry being iterated
public:
    MapIterator(void) {
        map = (const vector<EntryMap*>*)0;
    } ///< Construct an uninitialized iterator

    /// \brief Construct iterator at a specific position
    ///
    /// \param m is the list of EntryMaps
    /// \param cm is the position of the iterator within the EntryMap list
    /// \param ci is the position of the iterator within the specific EntryMap
    MapIterator(const vector<EntryMap*>* m, vector<EntryMap*>::const_iterator cm,
                list<SymbolRange>::const_iterator ci) {
        map = m;
        curmap = cm;
        curiter = ci;
    }

    /// \brief Copy constructor
    MapIterator(const MapIterator& op2) {
        map = op2.map;
        curmap = op2.curmap;
        curiter = op2.curiter;
    }
    const MapEntry* operator*(void) const {
        return (*curiter).entry;
    } ///< Return the SymbolEntry being pointed at
    MapIterator& operator++(void);  ///< Pre-increment the iterator
    MapIterator operator++(int4 i); ///< Post-increment the iterator

    /// \brief Assignment operator
    MapIterator& operator=(const MapIterator& op2) {
        map = op2.map;
        curmap = op2.curmap;
        curiter = op2.curiter;
        return *this;
    }

    /// \brief Equality operator
    bool operator==(const MapIterator& op2) const {
        if (curmap != op2.curmap)
            return false;
        if (curmap == map->end())
            return true;
        return (curiter == op2.curiter);
    }

    /// \brief Inequality operator
    bool operator!=(const MapIterator& op2) const {
        if (curmap != op2.curmap)
            return true;
        if (curmap == map->end())
            return false;
        return (curiter != op2.curiter);
    }
};

/// \brief Exception thrown when a function is added more than once to the database
///
/// Stores off the address of the function, so a handler can recover from the exception
/// and pick up the original symbol.
struct DuplicateFunctionError : public RecovError {
    Address address;     ///< Address of function causing the error
    string functionName; ///< Name of the function
    DuplicateFunctionError(const Address& addr, const string& nm) : RecovError("Duplicate Function") {
        address = addr;
        functionName = nm;
    } ///< Constructor
};

typedef map<uint8, Scope*> ScopeMap; ///< A map from id to Scope

/// \brief A collection of Symbol objects within a single (namespace or functional) scope
///
/// This acts as a traditional Symbol container, allowing them to be accessed by name, but
/// it also keeps track of how a Symbol is mapped into memory. It allows a Symbol to be looked up
/// by its location in memory, which is sensitive to the address of the code accessing the Symbol.
///
/// Capabilities include:
///   - Search for Symbols
///      - By name
///      - By storage address
///      - By type of Symbol
///      - Containing a range
///      - Overlapping a range
///   - Insert or remove a Symbol
///   - Add or remove SymbolEntry objects which associate Symbols with storage and the code that accesses it
///   - Modify properties of a Symbol
///
/// A scope also supports the idea of \b ownership of memory. In theory, for a Symbol in the scope, at
/// the code locations where the Symbol storage is valid, the scope \e owns the storage memory. In practice,
/// a Scope object knows about memory ranges where a Symbol might be \e discovered.  For instance, the
/// global Scope usually owns all memory in the \e ram address space.
class Scope {
    friend class Database;
    friend class ScopeCompare;
    RangeList rangetree;                       ///< Range of data addresses \e owned by \b this scope
    Scope* parent;                             ///< The parent scope
    Scope* owner;                              ///< Scope using \b this as a cache
    ScopeMap children;                         ///< Sorted list of child scopes
    void attachScope(Scope* child);            ///< Attach a new child Scope to \b this
    void detachScope(ScopeMap::iterator iter); ///< Detach a child Scope from \b this
    static uint8 hashScopeName(uint8 baseId, const string& nm);

protected:
    Architecture* glb;  ///< Architecture of \b this scope
    string name;        ///< Name of \b this scope
    string displayName; ///< Name to display in output
    Funcdata* fd;       ///< (If non-null) the function which \b this is the local Scope for
    uint8 uniqueId;     ///< Unique id for the scope, for deduping scope names, assigning symbol ids
    static const Scope* stackAddr(const Scope* scope1, const Scope* scope2, const Address& addr,
                                  const Address& usepoint, MapEntry** addrmatch);
    static const Scope* stackContainer(const Scope* scope1, const Scope* scope2, const Address& addr, int4 size,
                                       const Address& usepoint, MapEntry** addrmatch);
    static const Scope* stackClosestFit(const Scope* scope1, const Scope* scope2, const Address& addr, int4 size,
                                        const Address& usepoint, MapEntry** addrmatch);
    static const Scope* stackFunction(const Scope* scope1, const Scope* scope2, const Address& addr,
                                      Funcdata** addrmatch);
    static const Scope* stackExternalRef(const Scope* scope1, const Scope* scope2, const Address& addr,
                                         ExternRefSymbol** addrmatch);
    static const Scope* stackCodeLabel(const Scope* scope1, const Scope* scope2, const Address& addr,
                                       LabSymbol** addrmatch);

    const RangeList& getRangeTree(void) const {
        return rangetree;
    } ///< Access the address ranges owned by \b this Scope

    /// \brief Build an unattached Scope to be associated as a sub-scope of \b this
    ///
    /// This is a Scope object \e factory, intended to be called off of the global scope for building
    /// global namespace scopes.  Function scopes are handled differently.
    /// \param id is the globally unique id associated with the scope
    /// \param nm is the name of the new scope
    /// \return the new Scope object
    virtual Scope* buildSubScope(uint8 id, const string& nm) = 0;

    /// Attaches this scope to the given function as its local scope.
    virtual void restrictScope(Funcdata* f) {
        fd = f;
    }

    // These add/remove range are for scope \b discovery, i.e. we may
    // know an address belongs to a certain scope, without knowing any symbol
    virtual void addRange(AddrSpace* spc, uintb first,
                          uintb last); ///< Add a memory range to the ownership of \b this Scope
    virtual void removeRange(AddrSpace* spc, uintb first,
                             uintb last); ///< Remove a memory range from the ownership of \b this Scope

    /// \brief Put a Symbol into the name map
    ///
    /// \param sym is the preconstructed Symbol
    virtual void addSymbolInternal(Symbol* sym) = 0;

    /// \brief Add a new MapEntry to a Symbol, update the map from Address to Symbol
    ///
    /// \param sym is the given Symbol being mapped
    /// \param entry is the MapEntry to add
    virtual void addMapInternal(Symbol* sym, MapEntry* entry) = 0;

    /// \brief Add a new DynamicEntry to a Symbol
    ///
    /// \param sym is the given Symbol being mapped
    /// \param entry is the DynamicEntry to add
    virtual void addDynamicMapInternal(Symbol* sym, DynamicEntry* entry) = 0;
    void addMap(MapEntry* entry);         ///< Integrate a MapEntry into the range maps
    void addDynamic(DynamicEntry* entry); ///< Integrate a DynamicEntry into the Scope
    void setSymbolId(Symbol* sym, uint8 id) const {
        sym->symbolId = id;
    } ///< Adjust the id associated with a symbol
    void setDisplayName(const string& nm) {
        displayName = nm;
    } ///< Change name displayed in output
public:
#ifdef OPACTION_DEBUG
    mutable bool debugon;
    void turnOnDebug(void) const {
        debugon = true;
    }
    void turnOffDebug(void) const {
        debugon = false;
    }
#endif
    /// \brief Construct an empty scope, given a name and Architecture
    Scope(uint8 id, const string& nm, Architecture* g, Scope* own) {
        uniqueId = id;
        name = nm;
        displayName = nm;
        glb = g;
        parent = (Scope*)0;
        fd = (Funcdata*)0;
        owner = own;
#ifdef OPACTION_DEBUG
        debugon = false;
#endif
    }
    virtual ~Scope(void);                      ///< Destructor
    virtual MapIterator begin(void) const = 0; ///< Beginning iterator to mapped SymbolEntrys
    virtual MapIterator end(void) const = 0;   ///< Ending iterator to mapped SymbolEntrys
    virtual list<DynamicEntry*>::const_iterator
    beginDynamic(void) const = 0; ///< Beginning iterator to dynamic SymbolEntrys
    virtual list<DynamicEntry*>::const_iterator endDynamic(void) const = 0; ///< Ending iterator to dynamic SymbolEntrys
    virtual list<DynamicEntry*>::iterator beginDynamic(void) = 0; ///< Beginning iterator to dynamic SymbolEntrys
    virtual list<DynamicEntry*>::iterator endDynamic(void) = 0;   ///< Ending iterator to dynamic SymbolEntrys
    virtual void clear(void) = 0;                                 ///< Clear all symbols from \b this scope
    virtual void clearCategory(int4 cat) = 0; ///< Clear all symbols of the given category from \b this scope
    virtual void clearUnlocked(void) = 0;     ///< Clear all unlocked symbols from \b this scope
    virtual void
    clearUnlockedCategory(int4 cat) = 0; ///< Clear unlocked symbols of the given category from \b this scope

    /// \brief Let scopes internally adjust any caches
    ///
    /// This is called once after Architecture configuration is complete.
    virtual void adjustCaches(void) = 0;

    /// \brief Query if the given range is owned by \b this Scope
    ///
    /// All bytes in the range must be owned, and ownership can be informed by
    /// particular code that is accessing the range.
    /// \param addr is the starting address of the range
    /// \param size is the number of bytes in the range
    /// \param usepoint is the code address at which the given range is being accessed (may be \e invalid)
    /// \return true if \b this Scope owns the memory range
    virtual bool inScope(const Address& addr, int4 size, const Address& usepoint) const {
        return rangetree.inRange(addr, size);
    }

    virtual void removeSymbolMappings(Symbol* symbol) = 0; ///< Remove all SymbolEntrys from the given Symbol
    virtual void removeSymbol(Symbol* symbol) = 0;         ///< Remove the given Symbol from \b this Scope
    virtual void renameSymbol(Symbol* sym, const string& newname) = 0; ///< Rename a Symbol within \b this Scope

    /// \brief Change the data-type of a Symbol within \b this Scope
    ///
    /// If the size of the Symbol changes, any mapping (SymbolEntry) is adjusted
    /// \param sym is the given Symbol
    /// \param ct is the new data-type
    virtual void retypeSymbol(Symbol* sym, Datatype* ct) = 0;
    virtual void setAttribute(Symbol* sym, uint4 attr) = 0;     ///< Set boolean Varnode properties on a Symbol
    virtual void clearAttribute(Symbol* sym, uint4 attr) = 0;   ///< Clear boolean Varnode properties on a Symbol
    virtual void setDisplayFormat(Symbol* sym, uint4 attr) = 0; ///< Set the display format for a Symbol

    // Find routines only search the scope itself

    /// \brief Find a Symbol at a given address and \b usepoint
    ///
    /// \param addr is the given address
    /// \param usepoint is the point at which the Symbol is accessed (may be \e invalid)
    /// \return the matching SymbolEntry or NULL
    virtual MapEntry* findAddr(const Address& addr, const Address& usepoint) const = 0;

    /// \brief Find the smallest Symbol containing the given memory range
    ///
    /// \param addr is the starting address of the given memory range
    /// \param size is the number of bytes in the range
    /// \param usepoint is the point at which the Symbol is accessed (may be \e invalid)
    /// \return the matching SymbolEntry or NULL
    virtual MapEntry* findContainer(const Address& addr, int4 size, const Address& usepoint) const = 0;

    /// \brief Find Symbol which is the closest fit to the given memory range
    ///
    /// \param addr is the starting address of the given memory range
    /// \param size is the number of bytes in the range
    /// \param usepoint is the point at which the Symbol is accessed (may be \e invalid)
    /// \return the matching SymbolEntry or NULL
    virtual MapEntry* findClosestFit(const Address& addr, int4 size, const Address& usepoint) const = 0;

    /// \brief Find the function starting at the given address
    ///
    /// \param addr is the given starting address
    /// \return the matching Funcdata object or NULL
    virtual Funcdata* findFunction(const Address& addr) const = 0;

    /// \brief Find an \e external \e reference at the given address
    ///
    /// \param addr is the given address
    /// \return the matching ExternRefSymbol or NULL
    virtual ExternRefSymbol* findExternalRef(const Address& addr) const = 0;

    /// \brief Find a label Symbol at the given address
    ///
    /// \param addr is the given address
    /// \return the matching LabSymbol or NULL
    virtual LabSymbol* findCodeLabel(const Address& addr) const = 0;

    /// \brief Find first Symbol overlapping the given memory range
    ///
    /// \param addr is the starting address of the given range
    /// \param size is the number of bytes in the range
    /// \return an overlapping SymbolEntry or NULL if none exists
    virtual MapEntry* findOverlap(const Address& addr, int4 size) const = 0;

    /// \brief Find the last Symbol whose range ends before the given address
    ///
    /// \param addr is the given address
    /// \param usepoint is the point at which the Symbol is being accessed
    /// \return the matching MapEntry or NULL
    virtual MapEntry* findSymbolBefore(const Address& addr, const Address& usepoint) const = 0;

    /// \brief Find the first Symbol whose range begins after the given address
    ///
    /// \param addr is the given address
    /// \param usepoint is the point at which the Symbol is being accessed
    /// \return the matching MapEntry or NULL
    virtual MapEntry* findSymbolAfter(const Address& addr, const Address& usepoint) const = 0;

    /// \brief Find a Symbol by name within \b this Scope
    ///
    /// If there are multiple Symbols with the same name, all are passed back.
    /// \param nm is the name to search for
    /// \param res will contain any matching Symbols
    virtual void findByName(const string& nm, vector<Symbol*>& res) const = 0;

    /// \brief Check if the given name is occurs within the given scope path.
    ///
    /// Test for the presence of a symbol with the given name in either \b this scope or
    /// an ancestor scope up to but not including the given terminating scope.
    /// If the name is used \b true is returned.
    /// \param nm is the given name to test
    /// \param op2 is the terminating ancestor scope (or null)
    virtual bool isNameUsed(const string& nm, const Scope* op2) const = 0;

    /// \brief Convert an \e external \e reference to the referenced function
    ///
    /// \param sym is the Symbol marking the external reference
    /// \return the underlying Funcdata object or NULL if none exists
    virtual Funcdata* resolveExternalRefFunction(ExternRefSymbol* sym) const = 0;

    /// \brief Given an address and data-type, build a suitable generic symbol name
    ///
    /// \param addr is the given address
    /// \param pc is the address at which the name is getting used
    /// \param ct is a data-type used to inform the name
    /// \param index is a reference to an index used to make the name unique, which will be updated
    /// \param flags are boolean properties of the variable we need the name for
    /// \return the new variable name
    virtual string buildVariableName(const Address& addr, const Address& pc, Datatype* ct, int4& index,
                                     uint4 flags) const = 0;

    /// \brief Build a formal \b undefined name, used internally when a Symbol is not given a name
    ///
    /// \return a special internal name that won't collide with other names in \b this Scope
    virtual string buildUndefinedName(void) const = 0;

    /// \brief Produce a version of the given symbol name that won't collide with other names in \b this Scope
    ///
    /// \param nm is the given name
    /// \return return a unique version of the name
    virtual string makeNameUnique(const string& nm) const = 0;

    virtual void encode(Encoder& encoder) const = 0; ///< Encode \b this as a \<scope> element
    virtual void decode(Decoder& decoder) = 0;       ///< Decode \b this Scope from a \<scope> element

    /// \brief Restore attributes for \b this from a parent element that is not a Scope
    ///
    /// Attributes are read from the (already opened) element, prior to reading the
    /// \<scope> element specific to \b this Scope
    /// \param decoder is the stream decoder
    virtual void decodeWrappingAttributes(Decoder& decoder) {}
    virtual void printEntries(ostream& s) const = 0; ///< Dump a description of all SymbolEntry objects to a stream

    /// \brief Get the number of Symbols in the given category
    ///
    /// \param cat is the Symbol \e category
    /// \return the number in that \e category
    virtual int4 getCategorySize(int4 cat) const = 0;

    /// \brief Retrieve a Symbol by index within a specific \e category
    ///
    /// \param cat is the Symbol \e category
    /// \param ind is the index (within the category) of the Symbol
    /// \return the indicated Symbol or NULL if no Symbol with that index exists
    virtual Symbol* getCategorySymbol(int4 cat, int4 ind) const = 0;

    /// \brief Set the \e category and index for the given Symbol
    ///
    /// \param sym is the given Symbol
    /// \param cat is the \e category to set for the Symbol
    /// \param ind is, for the function_parameter category, the index position to set, and is unused for other
    /// categories
    virtual void setCategory(Symbol* sym, int4 cat, int4 ind) = 0;

    virtual MapEntry* addSymbol(const string& nm, Datatype* ct, const Address& addr, const Address& usepoint);

    const string& getName(void) const {
        return name;
    } ///< Get the name of the Scope
    const string& getDisplayName(void) const {
        return displayName;
    } ///< Get name displayed in output
    uint8 getId(void) const {
        return uniqueId;
    } ///< Get the globally unique id
    bool isGlobal(void) const {
        return (fd == (Funcdata*)0);
    } ///< Return \b true if \b this scope is global
    Funcdata* getFunction(void) const {
        return fd;
    } ///< Get function \b this is attached to, or null

    // The main global querying routines
    void queryByName(const string& nm, vector<Symbol*>& res) const;            ///< Look-up symbols by name
    Funcdata* queryFunction(const string& nm) const;                           ///< Look-up a function by name
    MapEntry* queryByAddr(const Address& addr, const Address& usepoint) const; ///< Get Symbol with matching address
    MapEntry* queryContainer(const Address& addr, int4 size,
                             const Address& usepoint) const; ///< Find the smallest containing Symbol
    MapEntry* queryProperties(const Address& addr, int4 size, const Address& usepoint,
                              uint4& flags) const;      ///< Find a Symbol or properties at the given address
    Funcdata* queryFunction(const Address& addr) const; ///< Look-up a function by address
    Funcdata*
    queryExternalRefFunction(const Address& addr) const;  ///< Look-up a function thru an \e external \e reference
    LabSymbol* queryCodeLabel(const Address& addr) const; ///< Look-up a code label by address

    Scope* resolveScope(const string& nm, bool strategy) const; ///< Find a child Scope of \b this
    Scope* discoverScope(const Address& addr, int4 sz,
                         const Address& usepoint); ///< Find the owning Scope of a given memory range
    ScopeMap::const_iterator childrenBegin() const {
        return children.begin();
    } ///< Beginning iterator of child scopes
    ScopeMap::const_iterator childrenEnd() const {
        return children.end();
    } ///< Ending iterator of child scopes
    void encodeRecursive(Encoder& encoder, bool onlyGlobal) const; ///< Encode all contained scopes to a stream
    void overrideSizeLockType(Symbol* sym,
                              Datatype* ct); ///< Change the data-type of a Symbol that is \e sizelocked
    void resetSizeLockType(Symbol* sym);     ///< Clear a Symbol's \e size-locked data-type
    void setThisPointer(Symbol* sym, bool val) {
        sym->setThisPointer(val);
    } ///< Toggle the given Symbol as the "this" pointer
    bool isSubScope(const Scope* scp) const;            ///< Is this a sub-scope of the given Scope
    string getFullName(void) const;                     ///< Get the full name of \b this Scope
    void getScopePath(vector<const Scope*>& vec) const; ///< Get the ordered list of scopes up to \b this
    const Scope*
    findDistinguishingScope(const Scope* op2) const; ///< Find first ancestor of \b this not shared by given scope
    Architecture* getArch(void) const {
        return glb;
    } ///< Get the Architecture associated with \b this
    Scope* getParent(void) const {
        return parent;
    } ///< Get the parent Scope (or NULL if \b this is the global Scope)
    Symbol* addSymbol(const string& nm, Datatype* ct); ///< Add a new Symbol \e without mapping it to an address
    MapEntry* addMapPoint(Symbol* sym, const Address& addr,
                          const Address& usepoint); ///< Map a Symbol to a specific address
    Symbol* addMapSym(Decoder& decoder);            ///< Parse a mapped Symbol from a \<mapsym> element
    FunctionSymbol* addFunction(const Address& addr, const string& nm);
    ExternRefSymbol* addExternalRef(const Address& addr, const Address& refaddr, const string& nm);
    LabSymbol* addCodeLabel(const Address& addr, const string& nm);
    Symbol* addDynamicSymbol(const string& nm, Datatype* ct, const Address& caddr, uint8 hash);
    Symbol* addEquateSymbol(const string& nm, uint4 format, uintb value, const Address& addr, uint8 hash);
    Symbol* addUnionFacetSymbol(const string& nm, Datatype* dt, int4 fieldNum, const Address& addr, uint8 hash);
    SymbolEntry* addSymbolWithConflict(const string& nm, Datatype* ct, Varnode* vn);
    string buildDefaultName(Symbol* sym, int4& base,
                            Varnode* vn) const; ///< Create a default name for the given Symbol
    bool isReadOnly(const Address& addr, int4 size, const Address& usepoint) const;
    void printBounds(ostream& s) const {
        rangetree.printBounds(s);
    } ///< Print a description of \b this Scope's \e owned memory ranges
};

/// \brief An in-memory implementation of the Scope interface.
///
/// This can act as a stand-alone Scope object or serve as an in-memory cache for
/// another implementation.  This implements a \b nametree, which is a
/// a set of Symbol objects (the set owns the Symbol objects). It also implements
/// a \b maptable, which is a list of rangemaps that own the SymbolEntry objects.
class ScopeInternal : public Scope {
    void decodeHole(Decoder& decoder);
    void decodeCollision(Decoder& decoder);
    void insertNameTree(Symbol* sym);
    SymbolNameTree::const_iterator findFirstByName(const string& nm) const;

protected:
    virtual Scope*
    buildSubScope(uint8 id,
                  const string& nm); ///< Build an unattached Scope to be associated as a sub-scope of \b this
    virtual void addSymbolInternal(Symbol* sym);
    virtual void addMapInternal(Symbol* sym, MapEntry* entry);
    virtual void addDynamicMapInternal(Symbol* sym, DynamicEntry* entry);
    SymbolNameTree nametree;          ///< The set of Symbol objects, sorted by name
    vector<EntryMap*> maptable;       ///< Rangemaps of SymbolEntry, one map for each address space
    vector<vector<Symbol*>> category; ///< References to Symbol objects organized by category
    list<DynamicEntry*> dynamicentry; ///< Dynamic symbol entries
    SymbolNameTree multiEntrySet;     ///< Set of symbols with multiple entries
    uint8 nextUniqueId;               ///< Next available symbol id
public:
    ScopeInternal(uint8 id, const string& nm, Architecture* g);             ///< Construct the Scope
    ScopeInternal(uint8 id, const string& nm, Architecture* g, Scope* own); ///< Construct as a cache
    virtual void clear(void);
    virtual void categorySanity(void); ///< Make sure Symbol categories are sane
    virtual void clearCategory(int4 cat);
    virtual void clearUnlocked(void);
    virtual void clearUnlockedCategory(int4 cat);
    virtual void adjustCaches(void);
    virtual ~ScopeInternal(void);
    virtual MapIterator begin(void) const;
    virtual MapIterator end(void) const;
    virtual list<DynamicEntry*>::const_iterator beginDynamic(void) const;
    virtual list<DynamicEntry*>::const_iterator endDynamic(void) const;
    virtual list<DynamicEntry*>::iterator beginDynamic(void);
    virtual list<DynamicEntry*>::iterator endDynamic(void);
    virtual void removeSymbolMappings(Symbol* symbol);
    virtual void removeSymbol(Symbol* symbol);
    virtual void renameSymbol(Symbol* sym, const string& newname);
    virtual void retypeSymbol(Symbol* sym, Datatype* ct);
    virtual void setAttribute(Symbol* sym, uint4 attr);
    virtual void clearAttribute(Symbol* sym, uint4 attr);
    virtual void setDisplayFormat(Symbol* sym, uint4 attr);

    virtual MapEntry* findAddr(const Address& addr, const Address& usepoint) const;
    virtual MapEntry* findContainer(const Address& addr, int4 size, const Address& usepoint) const;
    virtual MapEntry* findClosestFit(const Address& addr, int4 size, const Address& usepoint) const;
    virtual Funcdata* findFunction(const Address& addr) const;
    virtual ExternRefSymbol* findExternalRef(const Address& addr) const;
    virtual LabSymbol* findCodeLabel(const Address& addr) const;
    virtual MapEntry* findOverlap(const Address& addr, int4 size) const;
    virtual MapEntry* findSymbolBefore(const Address& addr, const Address& usepoint) const;
    virtual MapEntry* findSymbolAfter(const Address& addr, const Address& usepoint) const;

    virtual void findByName(const string& nm, vector<Symbol*>& res) const;
    virtual bool isNameUsed(const string& nm, const Scope* op2) const;
    virtual Funcdata* resolveExternalRefFunction(ExternRefSymbol* sym) const;

    virtual string buildVariableName(const Address& addr, const Address& pc, Datatype* ct, int4& index,
                                     uint4 flags) const;
    virtual string buildUndefinedName(void) const;
    virtual string makeNameUnique(const string& nm) const;
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
    virtual void printEntries(ostream& s) const;
    virtual int4 getCategorySize(int4 cat) const;
    virtual Symbol* getCategorySymbol(int4 cat, int4 ind) const;
    virtual void setCategory(Symbol* sym, int4 cat, int4 ind);
    void assignDefaultNames(int4& base); ///< Assign a default name (via buildVariableName) to any unnamed symbol
    set<Symbol*>::const_iterator beginMultiEntry(void) const {
        return multiEntrySet.begin();
    } ///< Start of symbols with more than one entry
    set<Symbol*>::const_iterator endMultiEntry(void) const {
        return multiEntrySet.end();
    } ///< End of symbols with more than one entry
};

/// \brief An Address range associated with the symbol Scope that owns it
///
/// As part of a rangemap, this forms a map from addresses to
/// \e namespace Scopes so that the decompiler can quickly find
/// the \e namespace Scope that holds the Symbol it sees accessed.
class ScopeMapper {
    friend class Database;
    /// \brief Helper class for \e not doing any sub-sorting of overlapping ScopeMapper ranges
    class NullSubsort {
    public:
        NullSubsort(void) {}                   ///< Constructor
        NullSubsort(bool val) {}               ///< Constructor given boolean
        NullSubsort(const NullSubsort& op2) {} ///< Copy constructor
        bool operator<(const NullSubsort& op2) {
            return false;
        } ///< Compare operation (does nothing)
    };

public:
    typedef Address linetype;        ///< The linear element for a rangemap
    typedef NullSubsort subsorttype; ///< The sub-sort object for a rangemap
    typedef Scope* inittype;         ///< Initialization data for a ScopeMapper
private:
    Scope* scope;  ///< The Scope owning this address range
    Address first; ///< The first address of the range
    Address last;  ///< The last address of the range
public:
    ScopeMapper(const inittype& data, const Address& f, const Address& l) {
        scope = data;
        first = f;
        last = l;
    } ///< Initialize the range (with the owning Scope)
    Address getFirst(void) const {
        return first;
    } ///< Get the first address in the range
    Address getLast(void) const {
        return last;
    } ///< Get the last address in the range
    NullSubsort getSubsort(void) const {
        return NullSubsort();
    } ///< Get the sub-subsort object
    Scope* getScope(void) const {
        return scope;
    } ///< Get the Scope owning this address range
};
typedef rangemap<ScopeMapper> ScopeResolve; ///< A map from address to the owning Scope

/// \brief A manager for symbol scopes for a whole executable
///
/// This is the highest level container for anything related to Scope and Symbol
/// objects, it indirectly holds the Funcdata objects as well, through the FunctionSymbol.
/// It acts as the formal \b symbol \b table for the decompiler. The API is mostly concerned
/// with the management of Scope objects.
///
/// A Scope object is initially registered via attachScope(), then it can looked up by name.
/// This class maintains the cross Scope search by address capability, implemented as a
/// map from an Address to the Scope that owns it.  For efficiency, this map is really
/// only applied to \e namespace Scopes, the global Scope and function Scopes are not
/// entered in the map.  This class also maintains a set of boolean properties that label
/// memory ranges.  This allows important properties like \e read-only and \e volatile to
/// be put down even if the Symbols aren't yet known.
class Database {
    Architecture* glb;                       ///< Architecture to which this symbol table is attached
    Scope* globalscope;                      ///< Quick reference to the \e global Scope
    ScopeResolve resolvemap;                 ///< Address to \e namespace map
    ScopeMap idmap;                          ///< Map from id to Scope
    partmap<Address, uint4> flagbase;        ///< Map of global properties
    bool idByNameHash;                       ///< True if scope ids are built from hash of name
    void clearResolve(Scope* scope);         ///< Clear the \e ownership ranges associated with the given Scope
    void clearReferences(Scope* scope);      ///< Clear any map references to the given Scope and its children
    void fillResolve(Scope* scope);          ///< Add the \e ownership ranges of the given Scope to the map
    Scope* parseParentTag(Decoder& decoder); ///< Figure out parent scope given \<parent> tag.
public:
    Database(Architecture* g, bool idByName); ///< Constructor
    ~Database(void);                          ///< Destructor
    Architecture* getArch(void) const {
        return glb;
    } ///< Get the Architecture associate with \b this
    void adjustCaches(void);                             ///< Let scopes adjust after configuration is finished
    void attachScope(Scope* newscope, Scope* parent);    ///< Register a new Scope
    void deleteScope(Scope* scope);                      ///< Delete the given Scope and all its sub-scopes
    void deleteSubScopes(Scope* scope);                  ///< Delete all sub-scopes of the given Scope
    void clearUnlocked(Scope* scope);                    ///< Clear unlocked Symbols owned by the given Scope
    void setRange(Scope* scope, const RangeList& rlist); ///< Set the \e ownership range for a Scope
    void addRange(Scope* scope, AddrSpace* spc, uintb first,
                  uintb last); ///< Add an address range to the \e ownership of a Scope
    void removeRange(Scope* scope, AddrSpace* spc, uintb first,
                     uintb last); ///< Remove an address range from \e ownership of a Scope
    Scope* getGlobalScope(void) const {
        return globalscope;
    } ///< Get the global Scope
    Scope* resolveScope(uint8 id) const; ///< Look-up a Scope by id
    Scope* resolveScopeFromSymbolName(const string& fullname, string& basename, Scope* start) const;
    Scope* findCreateScope(uint8, const string& nm,
                           Scope* parent); /// Find (and if not found create) a specific subscope
    Scope* findCreateScopeFromSymbolName(const string& fullname, string& basename, Scope* start);
    const Scope* mapScope(const Scope* qpoint, const Address& addr, const Address& usepoint) const;
    Scope* mapScope(Scope* qpoint, const Address& addr, const Address& usepoint);
    uint4 getProperty(const Address& addr) const {
        return flagbase.getValue(addr);
    } ///< Get boolean properties at the given address
    void setPropertyRange(uint4 flags, const Range& range); ///< Set boolean properties over a given memory range
    void clearPropertyRange(uint4 flags,
                            const Range& range); ///< Clear boolean properties over a given memory range
    void setProperties(const partmap<Address, uint4>& newflags) {
        flagbase = newflags;
    } ///< Replace the property map
    const partmap<Address, uint4>& getProperties(void) const {
        return flagbase;
    } ///< Get the entire property map
    void encode(Encoder& encoder) const; ///< Encode the whole Database to a stream
    void decode(Decoder& decoder);       ///< Decode the whole database from a stream
    void decodeScope(Decoder& decoder,
                     Scope* newScope);        ///< Register and fill out a single Scope from an XML \<scope> tag
    Scope* decodeScopePath(Decoder& decoder); ///< Decode a namespace path and make sure each namespace exists
};

/// \param sc is the scope containing the new symbol
/// \param nm is the local name of the symbol
/// \param ct is the data-type of the symbol
inline Symbol::Symbol(Scope* sc, const string& nm, Datatype* ct) {
    scope = sc;
    name = nm;
    displayName = nm;
    nameDedup = 0;
    type = ct;
    flags = 0;
    dispflags = 0;
    category = no_category;
    catindex = 0;
    symbolId = 0;
    wholeCount = 0;
    depthScope = (const Scope*)0;
    depthResolution = 0;
}

/// \param sc is the scope containing the new symbol
inline Symbol::Symbol(Scope* sc) {
    scope = sc;
    nameDedup = 0;
    type = (Datatype*)0;
    flags = 0;
    dispflags = 0;
    category = no_category;
    catindex = 0;
    symbolId = 0;
    wholeCount = 0;
    depthScope = (const Scope*)0;
    depthResolution = 0;
}

// Converted declaration source: varmap_interface.cppm

extern AttributeId ATTRIB_LOCK; ///< Marshaling attribute "lock"
extern AttributeId ATTRIB_MAIN; ///< Marshaling attribute "main"

extern ElementId ELEM_LOCALDB; ///< Marshaling element \<localdb>

/// \brief A symbol name recommendation with its associated storage location
///
/// The name is associated with a static Address and use point in the code. Symbols
/// present at the end of function decompilation without a name can acquire \b this name
/// if their storage matches.
class NameRecommend {
    Address addr;    ///< The starting address of the storage location
    Address useaddr; ///< The code address at the point of use
    int4 size;       ///< An optional/recommended size for the variable being stored
    string name;     ///< The local symbol name recommendation
    uint8 symbolId;  ///< Id associated with the original Symbol
public:
    NameRecommend(const Address& ad, const Address& use, int4 sz, const string& nm, uint8 id)
        : addr(ad), useaddr(use), size(sz), name(nm), symbolId(id) {} ///< Constructor
    const Address& getAddr(void) const {
        return addr;
    } ///< Get the storage address
    const Address& getUseAddr(void) const {
        return useaddr;
    } ///< Get the use point address
    int4 getSize(void) const {
        return size;
    } ///< Get the optional size
    string getName(void) const {
        return name;
    } ///< Get the recommended name
    uint8 getSymbolId(void) const {
        return symbolId;
    } ///< Get the original Symbol id
};

/// \brief A name recommendation for a particular dynamic storage location
///
/// A recommendation for a symbol name whose storage is dynamic. The storage
/// is identified using the DynamicHash mechanism and may or may not exist.
class DynamicRecommend {
    Address usePoint; ///< Use point of the Symbol
    uint8 hash;       ///< Hash encoding the Symbols environment
    string name;      ///< The local symbol name recommendation
    uint8 symbolId;   ///< Id associated with the original Symbol
public:
    DynamicRecommend(const Address& addr, uint8 h, const string& nm, uint8 id)
        : usePoint(addr), hash(h), name(nm), symbolId(id) {} ///< Constructor
    const Address& getAddress(void) const {
        return usePoint;
    } ///< Get the use point address
    uint8 getHash(void) const {
        return hash;
    } ///< Get the dynamic hash
    string getName(void) const {
        return name;
    } ///< Get the recommended name
    uint8 getSymbolId(void) const {
        return symbolId;
    } ///< Get the original Symbol id
};

/// \brief Data-type for a storage location when there is no Symbol (yet)
///
/// Allow a data-type to be fed into a specific storage location.  Currently
/// this only applies to input Varnodes.
class TypeRecommend {
    Address addr;       ///< Storage address of the Varnode
    Datatype* dataType; ///< Data-type to assign to the Varnode
public:
    TypeRecommend(const Address& ad, Datatype* dt) : addr(ad), dataType(dt) {} ///< Constructor
    const Address& getAddress(void) const {
        return addr;
    } ///< Get the storage address
    Datatype* getType(void) const {
        return dataType;
    } ///< Get the data-type
};

/// \brief Partial data-type information mapped to a specific range of bytes
///
/// This object gives a hint about the data-type for a sequence of bytes
/// starting at a specific address offset (typically on the stack). It describes
/// where the data-type starts, what data-type it might be, and how far it extends
/// from the start point (possibly as an array).
class RangeHint {
    friend class MapState;
    friend class ScopeLocal;

public:
    /// \brief The basic categorization of the range
    enum RangeType {
        fixed = 0,   ///< A data-type with a fixed size
        open = 1,    ///< An array with a (possibly unknown) number of elements
        endpoint = 2 ///< An (artificial) boundary to the range of bytes getting analyzed
    };
    /// \brief Boolean properties for the range
    enum {
        typelock = 1,      ///< Data-type for the range is locked
        copy_constant = 2, ///< Only a constant is COPYed into the range
        backfill = 4       ///< Reference is at end of the array, try to backfill
    };

private:
    uintb start;                      ///< Starting offset of \b this range of bytes
    int4 size;                        ///< Number of bytes in a single element of this range
    intb sstart;                      ///< A signed version of the starting offset
    Datatype* type;                   ///< Putative data-type for a single element of this range
    uint4 flags;                      ///< Additional boolean properties of this range
    RangeType rangeType;              ///< The type of range
    int4 highind;                     ///< Minimum upper bound on the array index (if \b this is \e open)
    void backfillToPoint(intb point); ///< Move \b start backward as close as possible to point
public:
    RangeHint(void) {} ///< Uninitialized constructor
    RangeHint(uintb st, int4 sz, intb sst, Datatype* ct, uint4 fl, RangeType rt, int4 hi) {
        start = st;
        size = sz;
        sstart = sst;
        type = ct;
        flags = fl;
        rangeType = rt;
        highind = hi;
    } ///< Initialized constructor
    bool isTypeLock(void) const {
        return ((flags & typelock) != 0);
    } ///< Is the data-type for \b this range locked
    bool isBackfill(void) const {
        return ((flags & backfill) != 0);
    } ///< Does \b this hint want to back fill its data-type
    bool isConstAbsorbable(const RangeHint* b) const; ///< Can another range by absorbed into \b this as a constant
    bool reconcile(const RangeHint* b) const;
    bool contain(const RangeHint* b) const;
    bool preferred(const RangeHint* b, bool reconcile) const;
    bool attemptJoin(RangeHint* b);                          ///< Try to concatenate another RangeHint onto \b this
    bool attemptBackfill(RangeHint* b);                      ///< Backfill another hint into space after \b this
    void backfillOpen(const Range& range, int4 maxElements); ///< Backfill \b this into given range up to a maximum
    void absorb(RangeHint* b);                               ///< Absorb the other RangeHint into \b this
    bool merge(RangeHint* b, AddrSpace* space,
               TypeFactory* typeFactory);     ///< Try to form the union of \b this with another RangeHint
    int4 compare(const RangeHint& op2) const; ///< Order \b this with another RangeHint
    static bool compareRanges(const RangeHint* a, const RangeHint* b) {
        return (a->compare(*b) < 0);
    } ///< Compare two RangeHint pointers
};

class ProtoModel;
class LoadGuard;

/// \brief A light-weight class for analyzing pointers and aliasing on the stack
///
/// The gather() method looks for pointer references into a specific AddressSpace
/// (usually the stack). Then hasLocalAlias() checks if a specific Varnode within
/// the AddressSpace is (possibly) aliased by one of the gathered pointer references.
class AliasChecker {
public:
    /// \brief A helper class holding a Varnode pointer reference and a possible index added to it
    struct AddBase {
        Varnode* base;  ///< The Varnode holding the base pointer
        Varnode* index; ///< The index value or NULL
        AddBase(Varnode* b, Varnode* i) {
            base = b;
            index = i;
        } ///< Constructor
    };

private:
    const Funcdata* fd;                            ///< Function being searched for aliases
    AddrSpace* space;                              ///< AddressSpace in which to search
    mutable vector<AddBase> addBase;               ///< Collection of pointers into the AddressSpace
    mutable vector<uintb> alias;                   ///< List of aliased addresses (as offsets)
    mutable bool calculated;                       ///< Have aliases been calculated
    uintb localExtreme;                            ///< Largest possible offset for a local variable
    uintb localBoundary;                           ///< Boundary offset separating locals and parameters
    mutable uintb aliasBoundary;                   ///< Shallowest alias
    int4 direction;                                ///< 1=stack grows negative, -1=positive
    void deriveBoundaries(const FuncProto& proto); ///< Set up basic boundaries for the stack layout
    void gatherInternal(void) const;               ///< Run through Varnodes looking for pointers into the stack
public:
    AliasChecker() {
        fd = (const Funcdata*)0;
        space = (AddrSpace*)0;
        calculated = false;
    } ///< Constructor
    void gather(const Funcdata* f, AddrSpace* spc, bool defer); ///< Gather Varnodes that point on the stack
    bool
    hasLocalAlias(Varnode* vn) const; ///< Return \b true if it looks like the given Varnode is aliased by a pointer
    void sortAlias(void) const;       ///< Sort the alias starting offsets
    const vector<AddBase>& getAddBase(void) const {
        return addBase;
    } ///< Get the collection of pointer Varnodes
    const vector<uintb>& getAlias(void) const {
        return alias;
    } ///< Get the list of alias starting offsets
    static void gatherAdditiveBase(Varnode* startvn, vector<AddBase>& addbase);
    static uintb gatherOffset(Varnode* vn);
};

/// \brief A container for hints about the data-type layout of an address space
///
/// A collection of data-type hints for the address space (as RangeHint objects) can
/// be collected from Varnodes, HighVariables or other sources, using the
/// gatherVarnodes(), gatherHighs(), and gatherOpen() methods. This class can then sort
/// and iterate through the RangeHint objects.
class MapState {
    AddrSpace* spaceid;                ///< The address space being analyzed
    RangeList range;                   ///< The subset of ranges, within the whole address space to analyze
    RangeList paramRange;              ///< Part of address space dedicated to parameters
    vector<RangeHint*> maplist;        ///< The list of collected RangeHints
    vector<RangeHint*>::iterator iter; ///< The current iterator into the RangeHints
    Datatype* defaultType;             ///< The default data-type to use for RangeHints
    AliasChecker checker;              ///< A collection of pointer Varnodes into our address space
    bool paramRangeHit;                ///< \b true if we see open reference to stack region reserved for parameters
    void addGuard(const LoadGuard& guard, OpCode opc,
                  TypeFactory* typeFactory);                    ///< Add LoadGuard record as a hint to the collection
    bool adjustOutOfRange(uintb& st, Datatype*& ct, uint4& fl); ///< Try to adjust a hint that is out of range
    void addRange(uintb st, Datatype* ct, uint4 fl, RangeHint::RangeType rt,
                  int4 hi); ///< Add a hint to the collection
    void addFixedType(uintb start, Datatype* ct, uint4 flags,
                      TypeFactory* types); ///< Add a fixed reference to a specific data-type
    void reconcileDatatypes(void);         ///< Decide on data-type for RangeHints at the same address
    static bool isReadActive(Varnode* vn); ///< Is the given Varnode read by an active operation
public:
#ifdef OPACTION_DEBUG
    mutable bool debugon;
    mutable Architecture* glb;
    void turnOnDebug(Architecture* g) const {
        debugon = true;
        glb = g;
    }
    void turnOffDebug(void) const {
        debugon = false;
    }
#endif
    MapState(AddrSpace* spc, const RangeList& rn, const RangeList& pm, Datatype* dt); ///< Constructor
    ~MapState(void);                                                                  ///< Destructor
    bool initialize(void); ///< Initialize the hint collection for iteration
    bool hasParamRangeHit(void) const {
        return paramRangeHit;
    } ///< Return \b true if reference into parameter stack region has been seen
    void sortAlias(void) {
        checker.sortAlias();
    } ///< Sort the alias starting offsets
    const vector<uintb>& getAlias(void) {
        return checker.getAlias();
    } ///< Get the list of alias starting offsets
    void gatherSymbols(const EntryMap* rangemap); ///< Add Symbol information as hints to the collection
    void gatherVarnodes(const Funcdata& fd);      ///< Add stack Varnodes as hints to the collection
    void gatherOpen(const Funcdata& fd);          ///< Add pointer references as hints to the collection
    /// Returns the gathered range-hint count for aggregate stack-mapping telemetry.
    /// @return Number of candidate stack ranges collected before symbol reconstruction.
    [[nodiscard]] std::size_t hintCount(void) const {
        return maplist.size();
    }
    RangeHint* next(void) {
        return *iter;
    } ///< Get the current RangeHint in the collection
    bool getNext(void) {
        ++iter;
        if (iter == maplist.end())
            return false;
        return true;
    } ///< Advance the iterator, return \b true if another hint is available
};

/// \brief A Symbol scope for \e local variables of a particular function.
///
/// This acts like any other variable Scope, but is associated with a specific function
/// and the address space where the function maps its local variables and parameters, typically
/// the \e stack space. This object in addition to managing the local Symbols, builds up information
/// about the \e stack address space: what portions of it are used for mapped local variables, what
/// portions are used for temporary storage (not mapped), and what portion is for parameters.
class ScopeLocal : public ScopeInternal {
    AddrSpace* space;                    ///< Address space containing the local stack
    list<NameRecommend> nameRecommend;   ///< Symbol name recommendations for specific addresses
    list<DynamicRecommend> dynRecommend; ///< Symbol name recommendations for dynamic locations
    list<TypeRecommend> typeRecommend;   ///< Data-types for specific storage locations
    uintb minParamOffset;                ///< Minimum offset of parameter passed (to a called function) on the stack
    uintb maxParamOffset;                ///< Maximum offset of parameter passed (to a called function) on the stack
    bool stackGrowsNegative; ///< Marked \b true if the stack is considered to \e grow towards smaller offsets
    bool rangeLocked;        ///< True if the subset of addresses \e mapped to \b this scope has been locked
    bool overlapProblems;    ///< True if the last \b restructure had overlapping variable problems
    bool openParamRefs;      ///< True if we have seen references into the stack region reserved for parameters
    bool adjustFit(RangeHint& a) const;   ///< Make the given RangeHint fit in the current Symbol map
    void createEntry(const RangeHint& a); ///< Create a Symbol entry corresponding to the given (fitted) RangeHint
    /// Merge hints into a formal Symbol layout and count successful local entries.
    /// @param state Collected range hints being reconciled against stack storage.
    /// @param created_entry_count Receives the number of mapped symbols created by this pass.
    /// @return Whether some overlapping variable ranges could not be reconciled.
    bool restructure(MapState& state, std::uint64_t& created_entry_count);
    void markUnaliased(const vector<uintb>& alias);        ///< Mark all local symbols for which there are no aliases
    void fakeInputSymbols(void);                           ///< Make sure all stack inputs have an associated Symbol
    void addRecommendName(Symbol* sym);                    ///< Convert the given symbol to a name recommendation
    void collectNameRecs(void);                            ///< Collect names of unlocked Symbols on the stack
    void annotateRawStackPtr(void);                        ///< Generate placeholder PTRSUB off of stack pointer
    void checkUnaliasedReturn(const vector<uintb>& alias); ///< Determine if return storage is mapped
public:
    ScopeLocal(uint8 id, AddrSpace* spc, Funcdata* fd, Architecture* g); ///< Constructor
    virtual ~ScopeLocal(void) {}                                         ///< Destructor

    AddrSpace* getSpaceId(void) const {
        return space;
    } ///< Get the associated (stack) address space

    /// \brief Return \b true if \b restructure analysis discovered overlapping variables
    bool hasOverlapProbems(void) const {
        return overlapProblems;
    }

    /// \brief Is this a storage location for \e unaffected registers
    ///
    /// \param vn is the Varnode storing an \e unaffected register
    /// \return \b true is the Varnode can be used as unaffected storage
    bool isUnaffectedStorage(Varnode* vn) const {
        return (vn->getSpace() == space);
    }

    bool isUnmappedUnaliased(Varnode* vn) const; ///< Check if a given unmapped Varnode should be treated as unaliased.

    bool hasOpenParamRefs(void) const {
        return openParamRefs;
    } ///< Return \b true if we have seen refs into parameter region

    void markNotMapped(AddrSpace* spc, uintb first, int4 sz,
                       bool param); ///< Mark a specific address range is not mapped

    // Routines that are specific to one address space
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
    virtual void decodeWrappingAttributes(Decoder& decoder);
    virtual string buildVariableName(const Address& addr, const Address& pc, Datatype* ct, int4& index,
                                     uint4 flags) const;
    void resetLocalWindow(void); ///< Reset the set of addresses that are considered mapped by the scope to the default
    void restructureVarnode(bool aliasyes); ///< Layout mapped symbols based on Varnode information
    SymbolEntry* remapSymbol(Symbol* sym, const Address& addr, const Address& usepoint);
    SymbolEntry* remapSymbolDynamic(Symbol* sym, uint8 hash, const Address& usepoint);
    void recoverNameRecommendationsForSymbols(void);
    void applyTypeRecommendations(void); ///< Try to apply recommended data-type information
    bool hasTypeRecommendations(void) const {
        return !typeRecommend.empty();
    } ///< Are there data-type recommendations
    void addTypeRecommendation(const Address& addr, Datatype* dt); ///< Add a new data-type recommendation
    void addNameRecommendation(const Address& addr, const Address& useaddr, int4 size, const string& name);
    ///< Add a provider-supplied local name recommendation
};

// Converted declaration source: dynamic_interface.cppm

/// \brief An edge between a Varnode and a PcodeOp
///
/// A DynamicHash is defined on a sub-graph of the data-flow, and this defines an edge
/// in the sub-graph.  The edge can either be from an input Varnode to the PcodeOp
/// that reads it, or from a PcodeOp to the Varnode it defines.
class ToOpEdge {
    const PcodeOp* op; ///< The PcodeOp defining the edge
    int4 slot;         ///< Slot containing the input Varnode or -1 for the p-code op output
public:
    ToOpEdge(const PcodeOp* o, int4 s) {
        op = o;
        slot = s;
    } ///< Constructor
    const PcodeOp* getOp(void) const {
        return op;
    } ///< Get the PcodeOp defining the edge
    int4 getSlot(void) const {
        return slot;
    } ///< Get the slot of the starting Varnode
    bool operator<(const ToOpEdge& op2) const; ///< Compare two edges based on PcodeOp
    uint4 hash(uint4 reg) const;               ///< Hash \b this edge into an accumulator
};

/// \brief A hash utility to uniquely identify a temporary Varnode in data-flow
///
/// Most Varnodes can be identified within the data-flow graph by their storage address
/// and the address of the PcodeOp that defines them.  For temporary registers,
/// this does not work because the storage address is ephemeral. This class allows
/// Varnodes like temporary registers (and constants) to be robustly identified
/// by hashing details of the local data-flow.
///
/// This class, when presented a Varnode via calcHash(), calculates a hash (getHash())
/// and an address (getAddress()) of the PcodeOp most closely associated with the Varnode,
/// either the defining op or the op directly reading the Varnode.
/// There are actually four hash variants that can be calculated, labeled 0, 1, 2, or 3,
/// which incrementally hash in a larger portion of data-flow.  The method uniqueHash() selects
/// the simplest variant that causes the hash to be unique for the Varnode, among all
/// the Varnodes that share the same address.
///
/// The variant index is encoded in the hash, so the hash and the address are enough information
/// to uniquely identify the Varnode. This is what is stored in the symbol table for
/// a \e dynamic Symbol.
class DynamicHash {
    uint4 vnproc;     ///< Number of Varnodes processed in the \b markvn list so far
    uint4 opproc;     ///< Number of PcodeOps processed in the \b markop list so far
    uint4 opedgeproc; ///< Number of edges processed in the \b opedge list

    vector<const PcodeOp*> markop; ///< List of PcodeOps in the sub-graph being hashed
    vector<const Varnode*> markvn; ///< List of Varnodes is the sub-graph being hashed
    vector<const Varnode*> vnedge; ///< A staging area for Varnodes before formally adding to the sub-graph
    vector<ToOpEdge> opedge;       ///< The edges in the sub-graph

    Address addrresult;                  ///< Address most closely associated with variable
    uint8 hash;                          ///< The calculated hash value
    void buildVnUp(const Varnode* vn);   ///< Add in the edge between the given Varnode and its defining PcodeOp
    void buildVnDown(const Varnode* vn); ///< Add in edges between the given Varnode and any PcodeOp that reads it
    void buildOpUp(const PcodeOp* op);   ///< Move input Varnodes for the given PcodeOp into staging
    void buildOpDown(const PcodeOp* op); ///< Move the output Varnode for the given PcodeOp into staging
    void gatherUnmarkedVn(void);         ///< Move staged Varnodes into the sub-graph and mark them
    void gatherUnmarkedOp(void);         ///< Mark any new PcodeOps in the sub-graph
    void pieceTogetherHash(const Varnode* root, uint4 method); ///< Clean-up and piece together formal hash value
    static void moveOffSkip(const PcodeOp*& op,
                            int4& slot); ///< Convert given PcodeOp to a non-skip op by following data-flow
    static void dedupVarnodes(vector<Varnode*>& varlist); ///< Remove any duplicate Varnodes in given list
public:
    void clear(void);                                 ///< Called for each additional hash (after the first)
    void calcHash(const Varnode* root, uint4 method); ///< Calculate the hash for given Varnode and method
    void calcHash(const PcodeOp* op, int4 slot,
                  uint4 method);                                 ///< Calculate hash for given PcodeOp, slot, and method
    void uniqueHash(const Varnode* root, Funcdata* fd);          ///< Select a unique hash for the given Varnode
    void uniqueHash(const PcodeOp* op, int4 slot, Funcdata* fd); ///< Select unique hash for given PcodeOp and slot
    Varnode* findVarnode(const Funcdata* fd, const Address& addr, uint8 h);
    PcodeOp* findOp(const Funcdata* fd, const Address& addr, uint8 h);
    uint8 getHash(void) const {
        return hash;
    } ///< Get the (current) hash

    const Address& getAddress(void) const {
        return addrresult;
    } ///< Get the (current) address
    static void gatherFirstLevelVars(vector<Varnode*>& varlist, const Funcdata* fd, const Address& addr, uint8 h);
    static void gatherOpsAtAddress(vector<PcodeOp*>& opList, const Funcdata* fd, const Address& addr);
    static int4 getSlotFromHash(uint8 h);      ///< Retrieve the encoded slot from a hash
    static uint4 getMethodFromHash(uint8 h);   ///< Retrieve the encoded method from a hash
    static uint4 getOpCodeFromHash(uint8 h);   ///< Retrieve the encoded op-code from a hash
    static uint4 getPositionFromHash(uint8 h); ///< Retrieve the encoded position from a hash
    static uint4 getTotalFromHash(uint8 h);    ///< Retrieve the encoded collision total from a hash
    static bool getIsNotAttached(uint8 h);     ///< Retrieve the attachment boolean from a hash
    static void clearTotalPosition(uint8& h);  ///< Clear the collision total and position fields within a hash
    static uint4 getComparable(uint8 h) {
        return (uint4)h;
    } ///< Get only the formal hash for comparing
    static const uint4 transtable[]; ///< Translation of op-codes to hash values
};

// Converted declaration source: expression_interface.cppm

/// \brief An edge in a data-flow path or graph
///
/// A minimal node for traversing expressions in the data-flow
struct PcodeOpNode {
    PcodeOp* op; ///< The p-code end-point of the edge
    int4 slot;   ///< Slot indicating the input Varnode end-point of the edge
    PcodeOpNode(void) {
        op = (PcodeOp*)0;
        slot = 0;
    } ///< Unused constructor
    PcodeOpNode(PcodeOp* o, int4 s) {
        op = o;
        slot = s;
    } ///< Constructor
    bool operator<(const PcodeOpNode& op2) const; ///< Simple comparator for putting edges in a sorted container
    static bool compareByHigh(const PcodeOpNode& a,
                              const PcodeOpNode& b); ///< Compare Varnodes by their HighVariable
};

/// Compare PcodeOps (as pointers) first, then slot
/// \param op2 is the other edge to compare with \b this
/// \return true if \b this should come before the other PcodeOp
inline bool PcodeOpNode::operator<(const PcodeOpNode& op2) const {
    if (op != op2.op)
        return (op->getSeqNum().getTime() < op2.op->getSeqNum().getTime());
    if (slot != op2.slot)
        return (slot < op2.slot);
    return false;
}

/// Allow a sorting that groups together input Varnodes with the same HighVariable
/// \param a is the first Varnode to compare
/// \param b is the second Varnode to compare
/// \return true is \b a should come before \b b
inline bool PcodeOpNode::compareByHigh(const PcodeOpNode& a, const PcodeOpNode& b) {
    return a.op->getIn(a.slot)->getHigh() < b.op->getIn(b.slot)->getHigh();
}

/// \brief Node for a forward traversal of a Varnode expression
struct TraverseNode {
    enum {
        actionalt = 1,     ///< Alternate path traverses a solid action or \e non-incidental COPY
        indirect = 2,      ///< Main path traverses an INDIRECT
        indirectalt = 4,   ///< Alternate path traverses an INDIRECT
        lsb_truncated = 8, ///< Least significant byte(s) of original value have been truncated
        concat_high = 0x10 ///< Original value has been concatented as \e most significant portion
    };
    const Varnode* vn; ///< Varnode at the point of traversal
    uint4 flags;       ///< Flags associated with the node
    TraverseNode(const Varnode* v, uint4 f) {
        vn = v;
        flags = f;
    } ///< Constructor
    static bool isAlternatePathValid(const Varnode* vn, uint4 flags);
};

/// \brief Static methods for determining if two boolean expressions are the \b same or \b complementary
///
/// Traverse (upto a specific depth) the two boolean expressions consisting of BOOL_AND, BOOL_OR, and
/// BOOL_XOR operations.  Leaf operators in the expression can be other operators with boolean output (INT_LESS,
/// INT_SLESS, etc.).
class BooleanMatch {
    static bool sameOpComplement(PcodeOp* bin1op, PcodeOp* bin2op);
    static bool varnodeSame(Varnode* a, Varnode* b);

public:
    enum {
        same = 1,          ///< Pair always hold the same value
        complementary = 2, ///< Pair always hold complementary values
        uncorrelated = 3   ///< Pair values are uncorrelated
    };
    static int4 evaluate(Varnode* vn1, Varnode* vn2, int4 depth);
};

/// \brief A helper class for describing the similarity of the boolean condition between 2 CBRANCH operations
///
/// This class determines if two CBRANCHs share the same condition.  It also determines if the conditions
/// are complements of each other, and/or they are shared along only one path.
class BooleanExpressionMatch {
    static const int4 maxDepth; ///< Maximum depth to trace a boolean expression
    bool matchflip;             ///< True if the compared CBRANCH keys on the opposite boolean value of the root
public:
    bool verifyCondition(PcodeOp* op, PcodeOp* iop); ///< Perform the correlation test on two CBRANCH operations
    int4 getMultiSlot(void) const {
        return -1;
    } ///< Get the MULTIEQUAL slot in the critical path
    bool getFlip(void) const {
        return matchflip;
    } ///< Return \b true if the expressions are anti-correlated
};

/// Class representing a \e term in an additive expression
class AdditiveEdge {
    PcodeOp* op;   ///< Lone descendant reading the term
    int4 slot;     ///< The input slot of the term
    Varnode* vn;   ///< The term Varnode
    PcodeOp* mult; ///< The (optional) multiplier being applied to the term
public:
    AdditiveEdge(PcodeOp* o, int4 s, PcodeOp* m) {
        op = o;
        slot = s;
        vn = op->getIn(slot);
        mult = m;
    } ///< Constructor
    PcodeOp* getMultiplier(void) const {
        return mult;
    } ///< Get the multiplier PcodeOp
    PcodeOp* getOp(void) const {
        return op;
    } ///< Get the component PcodeOp adding in the term
    int4 getSlot(void) const {
        return slot;
    } ///< Get the slot reading the term
    Varnode* getVarnode(void) const {
        return vn;
    } ///< Get the Varnode term
};

/// \brief A class for ordering Varnode terms in an additive expression.
///
/// Given the final PcodeOp in a data-flow expression that sums 2 or more
/// Varnode \e terms, this class collects all the terms then allows
/// sorting of the terms to facilitate constant collapse and factoring simplifications.
class TermOrder {
    PcodeOp* root;                ///< The final PcodeOp in the expression
    vector<AdditiveEdge> terms;   ///< Collected terms
    vector<AdditiveEdge*> sorter; ///< An array of references to terms for quick sorting
    static bool additiveCompare(const AdditiveEdge* op1, const AdditiveEdge* op2);

public:
    TermOrder(PcodeOp* rt) {
        root = rt;
    } ///< Construct given root PcodeOp
    int4 getSize(void) const {
        return terms.size();
    } ///< Get the number of terms in the expression
    void collect(void);   ///< Collect all the terms in the expression
    void sortTerms(void); ///< Sort the terms using additiveCompare()
    const vector<AdditiveEdge*>& getSort(void) {
        return sorter;
    } ///< Get the sorted list of references
};

/// \brief A comparison operator for ordering terms in a sum
///
/// This is based on Varnode::termOrder which groups constants terms and
/// ignores multiplicative coefficients.
/// \param op1 is the first term to compare
/// \param op2 is the second term
/// \return \b true if the first term is less than the second
inline bool TermOrder::additiveCompare(const AdditiveEdge* op1, const AdditiveEdge* op2) {
    return (-1 == op1->getVarnode()->termOrder(op2->getVarnode()));
}

/// \brief Class for lightweight matching of two additive expressions
///
/// Collect (up to 2) terms along with any constants and coefficients.
//// Determine if two expressions are equivalent.
class AddExpression {
    /// \brief A term in the expression
    class Term {
        Varnode* vn; ///< The Varnode representing the term
        uintb coeff; ///< Multiplicative coefficient
    public:
        Term(void) {} ///< Uninitialized constructor
        Term(Varnode* v, uintb c) {
            vn = v;
            coeff = c;
        } ///< Constructor
        bool isEquivalent(const Term& op2) const; ///< Compare two terms for functional equivalence
    };
    uintb constval; ///< Collected constants in the expression
    int4 numTerms;  ///< Number of terms
    Term terms[2];  ///< Terms making up the expression
    void add(Varnode* vn, uintb coeff) {
        if (numTerms < 2)
            terms[numTerms++] = Term(vn, coeff);
    } ///< Add a term to the expression
    void gather(Varnode* vn, uintb coeff, int4 depth); ///< Gather terms in the expression from a root point
public:
    AddExpression(void) {
        constval = 0;
        numTerms = 0;
    } ///< Construct an empty expression
    void gatherTwoTermsSubtract(Varnode* a,
                                Varnode* b); ///< Walk expression given two roots being subtracted from one another
    void gatherTwoTermsAdd(Varnode* a, Varnode* b);    ///< Walk expression given two roots being added to each other
    void gatherTwoTermsRoot(Varnode* root);            ///< Gather up to 2 terms given root Varnode
    bool isEquivalent(const AddExpression& op2) const; ///< Determine if 2 expressions are equivalent
};

/// \brief A container for an expression manipulating a bitfield
///
/// The expression centers around either a CPUI_INSERT or a CPUI_EXTRACT op but encompasses multiple p-code ops
/// that represent either a single read of or single write to a bitfield within a structure.  This class recovers
/// the expected elements of the expression.  The method isValid() returns \b true if the expression has the
/// expected form and can be interpreted as a single read or write.
class BitFieldExpression {
protected:
    void getStructures(Datatype* dt, int4 initByteOff, int4 leastBitOff,
                       bool isBigEndian); ///< Recover the structure(s) holding the bitfield
public:
    TypeStruct* theStruct;        ///< Parent structure containing the bitfield
    const TypeBitField* bitfield; ///< Formal bitfield description
    int4 byteRangeOffset;         ///< Offset of byte range into encompassStruct
    int4 offsetToBitStruct;       ///< Offset of structure containing bitfield in encompassStruct
    const Varnode*
    recoverStructurePointer(const Varnode* vn,
                            int4 offset); ///< Recover the Varnode holding the pointer to the parent structure
    bool isValid(void) const {
        return (bitfield != (const TypeBitField*)0);
    } ///< Is \b this a valid bitfield expression
    static const TypeBitField*
    getPullField(const PcodeOp* pull); ///< Get field description corresponding to given ZPULL or SPULL
};

/// \brief A write to a bitfield stored in an explicit Varnode
///
/// The INSERT output is expected to be a associated with a (partial) symbol and
/// hold data-type information.
class InsertExpression : public BitFieldExpression {
public:
    const PcodeOp* insertOp;                          ///< INSERT op
    const Symbol* symbol;                             ///< Structure symbol represented by the INSERT output
    InsertExpression(const PcodeOp* insert);          ///< Construct from an INSERT
    static uintb getRangeMask(const PcodeOp* insert); ///< Get a mask representing the INSERTed range of bits
    static uintb getLSBMask(const PcodeOp* insert);   ///< Get mask of least significant bits matching INSERT size
};

/// \brief A write to a bitfield through a STORE op
///
/// The INSERT output is expected to hold data-type info.  A final STORE must be
/// present and a LOAD, recovering parts of the structure that are unaffected, may be present.
class InsertStoreExpression : public BitFieldExpression {
public:
    const PcodeOp* insertOp;                     ///< INSERT op
    const PcodeOp* loadOp;                       ///< LOAD op (may be null)
    const Varnode* structPtr;                    ///< Varnode holding pointer to the parent structure
    InsertStoreExpression(const PcodeOp* store); ///< Construct from a STORE
};

/// \brief A read of a bitfield via a ZPULL or SPULL operator
///
/// The first input to the operator must either be a (partial) symbol or be written by a LOAD.
class PullExpression : public BitFieldExpression {
public:
    const PcodeOp* pullOp;               ///< ZPULL or SPULL op
    const Symbol* symbol;                ///< Symbol holding the structure and bitfield (may be null)
    const PcodeOp* loadOp;               ///< LOAD reading bytes containing the bitfield (may be null)
    const Varnode* structPtr;            ///< Varnode holding pointer to the parent structure
    PullExpression(const PcodeOp* pull); ///< Construct from a ZPULL or SPULL
};

extern int4 functionalEqualityLevel(Varnode* vn1, Varnode* vn2, Varnode** res1, Varnode** res2);
extern bool functionalEquality(Varnode* vn1, Varnode* vn2);
extern bool functionalDifference(Varnode* vn1, Varnode* vn2, int4 depth);
extern Varnode* rootPointer(Varnode* vn, uintb& offset);
extern bool pointerEquality(Varnode* vn1, Varnode* vn2);

} // namespace ghidra

namespace ghidra {
// Implementation bodies co-located from: expression.cppm

// Port provenance: mechanically copied from Ghidra/Features/Decompiler/src/decompile/cpp/expression.cc.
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

/// \brief Return \b true if the alternate path looks more valid than the main path.
///
/// Two different paths from a common Varnode each terminate at a CALL, CALLIND, or RETURN.
/// Evaluate which path most likely represents actual parameter/return value passing,
/// based on traversal information about each path.
/// \param vn is the Varnode terminating the \e alternate path
/// \param flags indicates traversals for both paths
/// \return \b true if the alternate path is preferred
bool TraverseNode::isAlternatePathValid(const Varnode* vn, uint4 flags) {
    if ((flags & (indirect | indirectalt)) == indirect)
        // If main path traversed an INDIRECT but the alternate did not
        return true; // Main path traversed INDIRECT, alternate did not
    if ((flags & (indirect | indirectalt)) == indirectalt)
        return false; // Alternate path traversed INDIRECT, main did not
    if ((flags & actionalt) != 0)
        return true; // Alternate path traversed a dedicated COPY
    if (vn->loneDescend() == (PcodeOp*)0)
        return false;
    const PcodeOp* op = vn->getDef();
    if (op == (PcodeOp*)0)
        return true;
    while (op->isIncidentalCopy() && op->code() == CPUI_COPY) { // Skip any incidental COPY
        vn = op->getIn(0);
        if (vn->loneDescend() == (PcodeOp*)0)
            return false;
        op = vn->getDef();
        if (op == (PcodeOp*)0)
            return true;
    }
    return !op->isMarker(); // MULTIEQUAL or INDIRECT indicates multiple values
}

/// \brief Test if two operations with same opcode produce complementary boolean values
///
/// This only tests for cases where the opcode is INT_LESS or INT_SLESS and one of the
/// inputs is constant.
/// \param bin1op is the first p-code op to compare
/// \param bin2op is the second p-code op to compare
/// \return \b true if the two operations always produce complementary values
bool BooleanMatch::sameOpComplement(PcodeOp* bin1op, PcodeOp* bin2op) {
    OpCode opcode = bin1op->code();
    if ((opcode == CPUI_INT_SLESS) || (opcode == CPUI_INT_LESS)) {
        // Basically we test for the scenario like:  x < 9   8 < x
        int4 constslot = 0;
        if (bin1op->getIn(1)->isConstant())
            constslot = 1;
        if (!bin1op->getIn(constslot)->isConstant())
            return false;
        if (!bin2op->getIn(1 - constslot)->isConstant())
            return false;
        if (!varnodeSame(bin1op->getIn(1 - constslot), bin2op->getIn(constslot)))
            return false;
        uintb val1 = bin1op->getIn(constslot)->getOffset();
        uintb val2 = bin2op->getIn(1 - constslot)->getOffset();
        if (constslot != 0) {
            uintb tmp = val2;
            val2 = val1;
            val1 = tmp;
        }
        if (val1 + 1 != val2)
            return false;
        if ((val2 == 0) && (opcode == CPUI_INT_LESS))
            return false;               // Corner case for unsigned
        if (opcode == CPUI_INT_SLESS) { // Corner case for signed
            int4 sz = bin1op->getIn(constslot)->getSize();
            if (signbit_negative(val2, sz) && (!signbit_negative(val1, sz)))
                return false;
        }
        return true;
    }
    return false;
}

/// \brief Do the given Varnodes hold the same value, possibly as constants
///
/// \param a is the first Varnode to compare
/// \param b is the second Varnode
/// \return \b true if the Varnodes (always) hold the same value
bool BooleanMatch::varnodeSame(Varnode* a, Varnode* b) {
    if (a == b)
        return true;
    if (a->isConstant() && b->isConstant())
        return (a->getOffset() == b->getOffset());
    return false;
}

/// \brief Determine if two boolean Varnodes hold related values
///
/// The values may be the \e same, or opposite of each other (\e complementary).
/// Otherwise the values are \e uncorrelated.  The trees constructing each Varnode
/// are examined up to a maximum \b depth.  If this is exceeded \e uncorrelated is returned.
/// \param vn1 is the first boolean Varnode
/// \param vn2 is the second boolean Varnode
/// \param depth is the maximum depth to traverse in the evaluation
/// \return the correlation class
int4 BooleanMatch::evaluate(Varnode* vn1, Varnode* vn2, int4 depth) {
    if (vn1 == vn2)
        return same;
    PcodeOp *op1, *op2;
    OpCode opc1, opc2;
    if (vn1->isWritten()) {
        op1 = vn1->getDef();
        opc1 = op1->code();
        if (opc1 == CPUI_BOOL_NEGATE) {
            int res = evaluate(op1->getIn(0), vn2, depth);
            if (res == same) // Flip same <-> complementary result
                res = complementary;
            else if (res == complementary)
                res = same;
            return res;
        }
    } else {
        op1 = (PcodeOp*)0; // Don't give up before checking if op2 is BOOL_NEGATE
        opc1 = CPUI_MAX;
    }
    if (vn2->isWritten()) {
        op2 = vn2->getDef();
        opc2 = op2->code();
        if (opc2 == CPUI_BOOL_NEGATE) {
            int4 res = evaluate(vn1, op2->getIn(0), depth);
            if (res == same) // Flip same <-> complementary result
                res = complementary;
            else if (res == complementary)
                res = same;
            return res;
        }
    } else
        return uncorrelated;
    if (op1 == (PcodeOp*)0)
        return uncorrelated;
    if (!op1->isBoolOutput() || !op2->isBoolOutput())
        return uncorrelated;
    if (depth != 0 && (opc1 == CPUI_BOOL_AND || opc1 == CPUI_BOOL_OR || opc1 == CPUI_BOOL_XOR)) {
        if (opc2 == CPUI_BOOL_AND || opc2 == CPUI_BOOL_OR || opc2 == CPUI_BOOL_XOR) {
            if (opc1 == opc2 || (opc1 == CPUI_BOOL_AND && opc2 == CPUI_BOOL_OR) ||
                (opc1 == CPUI_BOOL_OR && opc2 == CPUI_BOOL_AND)) {
                int4 pair1 = evaluate(op1->getIn(0), op2->getIn(0), depth - 1);
                int4 pair2;
                if (pair1 == uncorrelated) {
                    pair1 = evaluate(op1->getIn(0), op2->getIn(1),
                                     depth - 1); // Try other possible pairing (commutative op)
                    if (pair1 == uncorrelated)
                        return uncorrelated;
                    pair2 = evaluate(op1->getIn(1), op2->getIn(0), depth - 1);
                } else {
                    pair2 = evaluate(op1->getIn(1), op2->getIn(1), depth - 1);
                }
                if (pair2 == uncorrelated)
                    return uncorrelated;
                if (opc1 == opc2) {
                    if (pair1 == same && pair2 == same)
                        return same;
                    else if (opc1 == CPUI_BOOL_XOR) {
                        if (pair1 == complementary && pair2 == complementary)
                            return same;
                        return complementary;
                    }
                } else { // Must be CPUI_BOOL_AND and CPUI_BOOL_OR
                    if (pair1 == complementary && pair2 == complementary)
                        return complementary; // De Morgan's Law
                }
            }
        }
    } else {
        // Two boolean output ops, compare them directly
        if (opc1 == opc2) {
            bool sameOp = true;
            int numInputs = op1->numInput();
            for (int i = 0; i < numInputs; ++i) {
                if (!varnodeSame(op1->getIn(i), op2->getIn(i))) {
                    sameOp = false;
                    break;
                }
            }
            if (sameOp) {
                return same;
            }
            if (sameOpComplement(op1, op2)) {
                return complementary;
            }
            return uncorrelated;
        }
        // Check if the binary ops are complements of one another
        int4 slot1 = 0;
        int4 slot2 = 0;
        bool reorder;
        if (opc1 != get_booleanflip(opc2, reorder))
            return uncorrelated;
        if (reorder)
            slot2 = 1;
        if (!varnodeSame(op1->getIn(slot1), op2->getIn(slot2)))
            return uncorrelated;
        if (!varnodeSame(op1->getIn(1 - slot1), op2->getIn(1 - slot2)))
            return uncorrelated;
        return complementary;
    }
    return uncorrelated;
}

const int4 BooleanExpressionMatch::maxDepth = 1;

bool BooleanExpressionMatch::verifyCondition(PcodeOp* op, PcodeOp* iop) {
    int4 res = BooleanMatch::evaluate(op->getIn(1), iop->getIn(1), maxDepth);
    if (res == BooleanMatch::uncorrelated)
        return false;
    matchflip = (res == BooleanMatch::complementary);
    if (op->isBooleanFlip())
        matchflip = !matchflip;
    if (iop->isBooleanFlip())
        matchflip = !matchflip;
    return true;
}

/// Assuming root->getOut() is the root of an expression formed with the
/// CPUI_INT_ADD op, collect all the Varnode \e terms of the expression.
void TermOrder::collect(void) {
    Varnode* curvn;
    PcodeOp* curop;
    PcodeOp *subop, *multop;

    vector<PcodeOp*> opstack; // Depth first traversal path
    vector<PcodeOp*> multstack;

    opstack.push_back(root);
    multstack.push_back((PcodeOp*)0);

    while (!opstack.empty()) {
        curop = opstack.back();
        multop = multstack.back();
        opstack.pop_back();
        multstack.pop_back();
        for (int4 i = 0; i < curop->numInput(); ++i) {
            curvn = curop->getIn(i);   // curvn is a node of the subtree IF
            if (!curvn->isWritten()) { // curvn is not defined by another operation
                terms.emplace_back(curop, i, multop);
                continue;
            }
            if (curvn->loneDescend() == (PcodeOp*)0) { // curvn has more then one use
                terms.emplace_back(curop, i, multop);
                continue;
            }
            subop = curvn->getDef();
            if (subop->code() != CPUI_INT_ADD) { // or if curvn is defined with some other type of op
                if ((subop->code() == CPUI_INT_MULT) && (subop->getIn(1)->isConstant())) {
                    PcodeOp* addop = subop->getIn(0)->getDef();
                    if ((addop != (PcodeOp*)0) && (addop->code() == CPUI_INT_ADD)) {
                        if (addop->getOut()->loneDescend() != (PcodeOp*)0) {
                            opstack.push_back(addop);
                            multstack.push_back(subop);
                            continue;
                        }
                    }
                }
                terms.emplace_back(curop, i, multop);
                continue;
            }
            opstack.push_back(subop);
            multstack.push_back(multop);
        }
    }
}

void TermOrder::sortTerms(void) {
    sorter.reserve(terms.size());
    for (vector<AdditiveEdge>::iterator iter = terms.begin(); iter != terms.end(); ++iter)
        sorter.push_back(&(*iter));

    sort(sorter.begin(), sorter.end(), additiveCompare);
}

/// The value \b true is returned if it can be proven that two terms add the same value to their
/// respective expressions.
/// \param op2 is the other term to compare with \b this
/// \return \b true if the terms are equivalent
bool AddExpression::Term::isEquivalent(const Term& op2) const {
    if (coeff != op2.coeff)
        return false;
    return functionalEquality(vn, op2.vn);
}

/// The value \b true is returned if it can be proven that the expressions always produce the same value.
/// \param op2 is the other expression to compare with \b this
/// \return \b true if the expressions are equivalent
bool AddExpression::isEquivalent(const AddExpression& op2) const {
    if (constval != op2.constval)
        return false;
    if (numTerms != op2.numTerms)
        return false;
    if (numTerms == 1) {
        if (terms[0].isEquivalent(op2.terms[0]))
            return true;
    } else if (numTerms == 2) {
        if (terms[0].isEquivalent(op2.terms[0]) && terms[1].isEquivalent(op2.terms[1]))
            return true;
        if (terms[0].isEquivalent(op2.terms[1]) && terms[1].isEquivalent(op2.terms[0]))
            return true;
    }
    return false;
}

/// Recursively collect terms, up to the given depth.  INT_ADD either contributes to the constant sum, or
/// it is recursively walked.  Term coefficients are collected from INT_MULT with a constant.
/// \param vn is the root of the (sub)expression
/// \param coeff is the current multiplicative coefficient of the subexpression
/// \param depth is the current depth
void AddExpression::gather(Varnode* vn, uintb coeff, int4 depth) {
    if (vn->isConstant()) {
        constval = constval + coeff * vn->getOffset();
        constval &= calc_mask(vn->getSize());
        return;
    }
    if (vn->isWritten()) {
        PcodeOp* op = vn->getDef();
        if (op->code() == CPUI_INT_ADD) {
            if (!op->getIn(1)->isConstant())
                depth -= 1;
            if (depth >= 0) {
                gather(op->getIn(0), coeff, depth);
                gather(op->getIn(1), coeff, depth);
                return;
            }
        } else if (op->code() == CPUI_INT_MULT) {
            if (op->getIn(1)->isConstant()) {
                coeff = coeff * op->getIn(1)->getOffset();
                coeff &= calc_mask(vn->getSize());
                gather(op->getIn(0), coeff, depth);
                return;
            }
        }
    }
    add(vn, coeff);
    return;
}

/// Gather up to two non-constant additive terms, given two root Varnodes that are being subtracted.
/// \param a is the first root
/// \param b is the second root being subtracted from the first
void AddExpression::gatherTwoTermsSubtract(Varnode* a, Varnode* b) {
    int4 depth = (a->isConstant() || b->isConstant()) ? 1 : 0;
    gather(a, (uintb)1, depth);
    gather(b, calc_mask(b->getSize()), depth);
}

/// Gather up to two non-constant additive terms, given two root Varnodes being added
/// \param a is the first root
/// \param b is the second root being added to the first
void AddExpression::gatherTwoTermsAdd(Varnode* a, Varnode* b) {
    int4 depth = (a->isConstant() || b->isConstant()) ? 1 : 0;
    gather(a, (uintb)1, depth);
    gather(b, (uintb)1, depth);
}

/// Gather up to two non-constant additive terms in the expression at the given root.
/// \param root is the root Varnode
void AddExpression::gatherTwoTermsRoot(Varnode* root) {
    gather(root, (uintb)1, 1);
}

/// Find the structure immediately containing the byte range described by the given data-type.
/// Then, given the least significant bit of the bitfield, find the structure immediately containing the bitfield,
/// which may be a different structure.
/// \param dt is the data-type describing the byte range
/// \param initByteOff is the initial offset of the byte range within the data-type (may be -1)
/// \param leastBitOff is the least significant bit of the bitfield within the byte range
/// \param isBigEndian is \b true if the data-type is stored in big endian memory
void BitFieldExpression::getStructures(Datatype* dt, int4 initByteOff, int4 leastBitOff, bool isBigEndian) {
    TypeStruct* encompassStruct;
    theStruct = (TypeStruct*)0;
    byteRangeOffset = (initByteOff < 0) ? 0 : initByteOff;
    if (dt->getMetatype() == TYPE_PARTIALSTRUCT) {
        TypePartialStruct* partial = (TypePartialStruct*)dt;
        Datatype* structTmp = partial->getParent();
        if (structTmp->getMetatype() != TYPE_STRUCT)
            return;
        byteRangeOffset += partial->getOffset();
        encompassStruct = (TypeStruct*)structTmp;
    } else if (dt->getMetatype() == TYPE_STRUCT) {
        encompassStruct = (TypeStruct*)dt;
    } else
        return;
    int8 offset = byteRangeOffset;
    leastBitOff /= 8;
    if (isBigEndian)
        offset += (dt->getSize() - leastBitOff - 1);
    else
        offset += leastBitOff;
    theStruct = encompassStruct;
    offsetToBitStruct = 0;
    for (;;) {
        int8 newoff;
        Datatype* tmpDt = theStruct->getSubType(offset, &newoff);
        if (tmpDt == (Datatype*)0)
            break;
        if (tmpDt->getMetatype() != TYPE_STRUCT)
            break;
        theStruct = (TypeStruct*)tmpDt;
        offsetToBitStruct += (offset - newoff);
        offset = newoff;
    }
}

const Varnode* BitFieldExpression::recoverStructurePointer(const Varnode* vn, int4 offset) {
    if (offset == 0 && theStruct->getSize() == vn->getSize())
        return vn;
    else if (vn->isWritten()) {
        const PcodeOp* ptrSub = vn->getDef();
        if (ptrSub->code() == CPUI_PTRSUB) {
            if ((int4)ptrSub->getIn(1)->getOffset() == offset) {
                return ptrSub->getIn(0);
            }
        }
    }

    if (offset != 0)
        return (const Varnode*)0;
    return vn;
}

/// \param pull is the given ZPULL or SPULL
/// \return the corresponding bitfield description or null
const TypeBitField* BitFieldExpression::getPullField(const PcodeOp* pull) {
    BitFieldExpression expr;
    const Varnode* inVn = pull->getIn(0);
    int4 leastBitOff = (int4)pull->getIn(1)->getOffset();
    int4 bitSize = (int4)pull->getIn(2)->getOffset();
    bool isBig = inVn->getSpace()->isBigEndian();
    Datatype* dt = inVn->getTypeReadFacing(pull);
    expr.getStructures(dt, 0, leastBitOff, isBig);
    if (expr.theStruct == (TypeStruct*)0)
        return (const TypeBitField*)0;
    BitRange range(expr.byteRangeOffset - expr.offsetToBitStruct, inVn->getSize(), leastBitOff, bitSize, isBig);
    return expr.theStruct->findMatchingBitField(range);
}

InsertExpression::InsertExpression(const PcodeOp* insert) {
    insertOp = insert;
    bitfield = (const TypeBitField*)0;
    const Varnode* value = insertOp->getOut();
    symbol = value->getHigh()->getSymbol();
    if (symbol == (const Symbol*)0)
        return;
    AddrSpace* spc = value->getSpace();
    int4 leastBitOff = (int4)insertOp->getIn(2)->getOffset();
    int4 bitSize = (int4)insertOp->getIn(3)->getOffset();
    getStructures(symbol->getType(), value->getHigh()->getSymbolOffset(), leastBitOff, spc->isBigEndian());
    if (theStruct == (TypeStruct*)0)
        return;
    BitRange range(byteRangeOffset - offsetToBitStruct, value->getSize(), leastBitOff, bitSize, spc->isBigEndian());
    bitfield = theStruct->findMatchingBitField(range);
}

/// \param insert is the CPUI_INSERT op
/// \return a mask with a 1 wherever bits are inserted by the op
uintb InsertExpression::getRangeMask(const PcodeOp* insert) {
    int4 leastBitOff = (int4)insert->getIn(2)->getOffset();
    int4 bitSize = (int4)insert->getIn(3)->getOffset();
    uintb res = 0;
    res = ~res;
    if (bitSize < 8 * sizeof(uintb))
        res = ~(res << bitSize);
    res <<= leastBitOff;
    return res;
}

/// \param insert is the CPUI_INSERT op
/// \return mask with of the least significant bits
uintb InsertExpression::getLSBMask(const PcodeOp* insert) {
    int4 bitSize = (int4)insert->getIn(3)->getOffset();
    uintb res = 0;
    res = ~res;
    if (bitSize < 8 * sizeof(uintb))
        res = ~(res << bitSize);
    return res;
}

InsertStoreExpression::InsertStoreExpression(const PcodeOp* store) {
    bitfield = (const TypeBitField*)0;
    structPtr = (Varnode*)0;
    theStruct = (TypeStruct*)0;
    loadOp = (PcodeOp*)0;
    const Varnode* value = store->getIn(2);
    if (!value->isWritten())
        return;
    insertOp = value->getDef();
    if (insertOp->code() != CPUI_INSERT)
        return;
    const Varnode* dest = insertOp->getIn(0); // dest can either be a constant or LOAD
    if (dest->isWritten()) {
        loadOp = dest->getDef();
        if (loadOp->code() != CPUI_LOAD)
            return;
    } else if (!dest->isConstant())
        return;
    AddrSpace* spc = store->getIn(0)->getSpaceFromConst();
    int4 leastBitOff = (int4)insertOp->getIn(2)->getOffset();
    int4 bitSize = (int4)insertOp->getIn(3)->getOffset();
    getStructures(value->getTypeDefFacing(), 0, leastBitOff, spc->isBigEndian());
    if (theStruct == (TypeStruct*)0)
        return;
    structPtr = recoverStructurePointer(store->getIn(1), byteRangeOffset);
    if (structPtr == (const Varnode*)0)
        return;
    BitRange range(byteRangeOffset - offsetToBitStruct, value->getSize(), leastBitOff, bitSize, spc->isBigEndian());
    bitfield = theStruct->findMatchingBitField(range);
}

PullExpression::PullExpression(const PcodeOp* pull) {
    pullOp = pull;
    bitfield = (const TypeBitField*)0;
    theStruct = (TypeStruct*)0;
    loadOp = (const PcodeOp*)0;
    structPtr = (const Varnode*)0;
    const Varnode* inVn = pullOp->getIn(0);
    AddrSpace* spc;
    Datatype* dt;
    int4 offset;
    if (inVn->isWritten() && inVn->getDef()->code() == CPUI_LOAD) {
        loadOp = inVn->getDef();
        spc = loadOp->getIn(0)->getSpaceFromConst();
        dt = inVn->getTypeReadFacing(pullOp);
        offset = 0;
    } else {
        symbol = inVn->getHigh()->getSymbol();
        if (symbol == (const Symbol*)0)
            return;
        spc = inVn->getSpace();
        dt = symbol->getType();
        offset = inVn->getHigh()->getSymbolOffset();
    }
    int4 leastBitOff = (int4)pullOp->getIn(1)->getOffset();
    int4 bitSize = (int4)pullOp->getIn(2)->getOffset();
    getStructures(dt, offset, leastBitOff, spc->isBigEndian());
    if (theStruct == (TypeStruct*)0)
        return;
    if (loadOp != (const PcodeOp*)0) {
        structPtr = recoverStructurePointer(loadOp->getIn(1), byteRangeOffset);
        if (structPtr == (const Varnode*)0)
            return;
    }
    BitRange range(byteRangeOffset - offsetToBitStruct, inVn->getSize(), leastBitOff, bitSize, spc->isBigEndian());
    bitfield = theStruct->findMatchingBitField(range);
}

/// \brief Perform basic comparison of two given Varnodes
///
/// Return
///   - 0 if \b vn1 and \b vn2 must hold same value
///   - -1 if they definitely don't hold same value
///   - 1 if the same value depends on ops writing to \b vn1 and \b vn2
/// \param vn1 is the first Varnode to compare
/// \param vn2 is the second
/// \return a code -1, 0, or 1
static int4 functionalEqualityLevel0(Varnode* vn1, Varnode* vn2) {
    if (vn1 == vn2)
        return 0;
    if (vn1->getSize() != vn2->getSize())
        return -1;
    if (vn1->isConstant()) {
        if (vn2->isConstant()) {
            return (vn1->getOffset() == vn2->getOffset()) ? 0 : -1;
        }
        return -1;
    }
    if (vn1->isFree() || vn2->isFree())
        return -1;
    return 1;
}

/// \brief Try to determine if \b vn1 and \b vn2 contain the same value
///
/// Return:
///    -  -1, if they do \b not, or if it can't be immediately verified
///    -   0, if they \b do hold the same value
///    -  >0, if the result is contingent on additional varnode pairs having the same value
/// In the last case, the varnode pairs are returned as (res1[i],res2[i]),
/// where the return value is the number of pairs.
/// \param vn1 is the first Varnode to compare
/// \param vn2 is the second Varnode
/// \param res1 is a reference to the first returned Varnode
/// \param res2 is a reference to the second returned Varnode
/// \return the result of the comparison
int4 functionalEqualityLevel(Varnode* vn1, Varnode* vn2, Varnode** res1, Varnode** res2) {
    int4 testval = functionalEqualityLevel0(vn1, vn2);
    if (testval != 1)
        return testval;
    if (!vn1->isWritten() || !vn2->isWritten()) {
        return -1; // Did not find at least one level of match
    }
    PcodeOp* op1 = vn1->getDef();
    PcodeOp* op2 = vn2->getDef();
    OpCode opc = op1->code();

    if (opc != op2->code())
        return -1;

    int4 num = op1->numInput();
    if (num != op2->numInput())
        return -1;
    if (op1->isMarker())
        return -1;
    if (op2->isCall())
        return -1;
    if (opc == CPUI_LOAD) {
        // FIXME: We assume two loads produce the same
        // result if the address is the same and the loads
        // occur in the same instruction
        if (op1->getAddr() != op2->getAddr())
            return -1;
    }
    if (num >= 3) {
        if (opc != CPUI_PTRADD)
            return -1; // If this is a PTRADD
        if (op1->getIn(2)->getOffset() != op2->getIn(2)->getOffset())
            return -1; // Make sure the elsize constant is equal
        num = 2;       // Otherwise treat as having 2 inputs
    }
    for (int4 i = 0; i < num; ++i) {
        res1[i] = op1->getIn(i);
        res2[i] = op2->getIn(i);
    }

    testval = functionalEqualityLevel0(res1[0], res2[0]);
    if (testval == 0) { // A match locks in this comparison ordering
        if (num == 1)
            return 0;
        testval = functionalEqualityLevel0(res1[1], res2[1]);
        if (testval == 0)
            return 0;
        if (testval < 0)
            return -1;
        res1[0] = res1[1]; // Match is contingent on second pair
        res2[0] = res2[1];
        return 1;
    }
    if (num == 1)
        return testval;
    int4 testval2 = functionalEqualityLevel0(res1[1], res2[1]);
    if (testval2 == 0) { // A match locks in this comparison ordering
        return testval;
    }
    int4 unmatchsize;
    if ((testval == 1) && (testval2 == 1))
        unmatchsize = 2;
    else
        unmatchsize = -1;

    if (!op1->isCommutative())
        return unmatchsize;
    // unmatchsize must be 2 or -1 here on a commutative operator,
    // try flipping
    int4 comm1 = functionalEqualityLevel0(res1[0], res2[1]);
    int4 comm2 = functionalEqualityLevel0(res1[1], res2[0]);
    if ((comm1 == 0) && (comm2 == 0))
        return 0;
    if ((comm1 < 0) || (comm2 < 0))
        return unmatchsize;
    if (comm1 == 0) {      // AND (comm2==1)
        res1[0] = res1[1]; // Left over unmatch is res1[1] and res2[0]
        return 1;
    }
    if (comm2 == 0) {      // AND (comm1==1)
        res2[0] = res2[1]; // Left over unmatch is res1[0] and res2[1]
        return 1;
    }
    // If we reach here (comm1==1) AND (comm2==1)
    if (unmatchsize == 2)     // If the original ordering wasn't impossible
        return 2;             // Prefer the original ordering
    Varnode* tmpvn = res2[0]; // Otherwise swap the ordering
    res2[0] = res2[1];
    res2[1] = tmpvn;
    return 2;
}

/// \brief Determine if two Varnodes hold the same value
///
/// Only return \b true if it can be immediately determined they are equivalent
/// \param vn1 is the first Varnode
/// \param vn2 is the second Varnode
/// \return true if they are provably equal
bool functionalEquality(Varnode* vn1, Varnode* vn2) {
    Varnode* buf1[2];
    Varnode* buf2[2];
    return (functionalEqualityLevel(vn1, vn2, buf1, buf2) == 0);
}

/// \brief Return true if vn1 and vn2 are verifiably different values
///
/// This is actually a rather speculative test
/// \param vn1 is the first Varnode to compare
/// \param vn2 is the second Varnode
/// \param depth is the maximum level to recurse while testing
/// \return \b true if they are different
bool functionalDifference(Varnode* vn1, Varnode* vn2, int4 depth) {
    PcodeOp *op1, *op2;
    int4 i, num;

    if (vn1 == vn2)
        return false;
    if ((!vn1->isWritten()) || (!vn2->isWritten())) {
        if (vn1->isConstant() && vn2->isConstant())
            return !(vn1->getAddr() == vn2->getAddr());
        if (vn1->isInput() && vn2->isInput())
            return false; // Might be the same
        if (vn1->isFree() || vn2->isFree())
            return false; // Might be the same
        return true;
    }
    op1 = vn1->getDef();
    op2 = vn2->getDef();
    if (op1->code() != op2->code())
        return true;
    num = op1->numInput();
    if (num != op2->numInput())
        return true;
    if (depth == 0)
        return true; // Different as far as we can tell
    depth -= 1;
    for (i = 0; i < num; ++i)
        if (functionalDifference(op1->getIn(i), op2->getIn(i), depth))
            return true;
    return false;
}

/// \brief Back-track as far as possible from a pointer Varnode thru PTRSUB, INT_ADD, and COPY collecting offsets
///
/// The pointer that is reached by back-tracking is returned, and any accumulated offset is passed back.
/// \param vn is the pointer Varnode
/// \param offset passes back the accumulated offset
/// \return the reached Varnode pointer
Varnode* rootPointer(Varnode* vn, uintb& offset) {
    offset = 0;
    for (;;) {
        if (!vn->isWritten())
            break;
        PcodeOp* op = vn->getDef();
        OpCode opc = op->code();
        if (opc == CPUI_PTRSUB) {
            offset += op->getIn(1)->getOffset();
            vn = op->getIn(0);
        } else if (opc == CPUI_INT_ADD) {
            Varnode* cvn = op->getIn(1);
            if (!cvn->isConstant())
                break;
            offset += cvn->getOffset();
            vn = op->getIn(0);
        } else if (opc == CPUI_COPY) {
            vn = op->getIn(0);
        } else
            break;
    }
    return vn;
}

/// \brief Determine if two pointer Varnodes always hold the same value
///
/// \param vn1 is the first pointer to compare
/// \param vn2 is the second pointer to compare
bool pointerEquality(Varnode* vn1, Varnode* vn2) {
    uintb off1, off2;

    if (vn1 == vn2)
        return true;
    vn1 = rootPointer(vn1, off1);
    vn2 = rootPointer(vn2, off2);
    if (off1 != off2)
        return false;
    return (vn1 == vn2);
}

} // namespace ghidra

namespace ghidra {
// Implementation bodies co-located from: variable.cppm

// Port provenance: mechanically copied from Ghidra/Features/Decompiler/src/decompile/cpp/variable.cc.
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

AttributeId ATTRIB_CLASS = AttributeId("class", 66);
AttributeId ATTRIB_REPREF = AttributeId("repref", 67);
AttributeId ATTRIB_SYMREF = AttributeId("symref", 68);

ElementId ELEM_HIGH = ElementId("high", 82);

/// Compare by offset within the group, then by size.
/// \param a is the first piece to compare
/// \param b is the other piece to compare
/// \return \b true if \b a should be ordered before the \b b
bool VariableGroup::PieceCompareByOffset::operator()(const VariablePiece* a, const VariablePiece* b) const {
    if (a->getOffset() != b->getOffset())
        return (a->getOffset() < b->getOffset());
    return (a->getSize() < b->getSize());
}

/// The VariablePiece takes partial ownership of \b this, via refCount.
/// \param piece is the new piece to add
void VariableGroup::addPiece(VariablePiece* piece) {
    piece->group = this;
    if (!pieceSet.insert(piece).second)
        throw LowlevelError("Duplicate VariablePiece");
    int4 pieceMax = piece->getOffset() + piece->getSize();
    if (pieceMax > size)
        size = pieceMax;
}

/// The adjustment amount must be positive, and this effectively increases the size of the group.
/// \param amt is the given amount to add to offsets
void VariableGroup::adjustOffsets(int4 amt) {
    set<VariablePiece*, VariableGroup::PieceCompareByOffset>::iterator iter;

    for (iter = pieceSet.begin(); iter != pieceSet.end(); ++iter) {
        (*iter)->groupOffset += amt;
    }
    size += amt;
}

void VariableGroup::removePiece(VariablePiece* piece) {
    pieceSet.erase(piece);
    // We currently don't adjust size here as removePiece is currently only called during clean up
}

/// Every VariablePiece in the given group is moved into \b this and the VariableGroup object is deleted.
/// There must be no matching VariablePieces with the same size and offset between the two groups
/// or a LowlevelError exception is thrown.
/// \param op2 is the given VariableGroup to merge into \b this
void VariableGroup::combineGroups(VariableGroup* op2) {
    set<VariablePiece*, VariableGroup::PieceCompareByOffset>::iterator iter = op2->pieceSet.begin();
    set<VariablePiece*, VariableGroup::PieceCompareByOffset>::iterator enditer = op2->pieceSet.end();

    while (iter != enditer) {
        VariablePiece* piece = *iter;
        ++iter;
        piece->transferGroup(this);
    }
}

/// Construct piece given a HighVariable and its position within the whole.
/// If \b this is the first piece in the group, allocate a new VariableGroup object.
/// \param h is the given HighVariable to treat as a piece
/// \param offset is the byte offset of the piece within the whole
/// \param grp is another HighVariable in the whole, or null if \b this is the first piece
VariablePiece::VariablePiece(HighVariable* h, int4 offset, HighVariable* grp) {
    high = h;
    groupOffset = offset;
    size = h->getInstance(0)->getSize();
    if (grp != (HighVariable*)0)
        group = grp->piece->getGroup();
    else
        group = new VariableGroup();
    group->addPiece(this);
}

VariablePiece::~VariablePiece(void) {
    group->removePiece(this);
    if (group->empty())
        delete group;
    else
        markIntersectionDirty();
}

void VariablePiece::markIntersectionDirty(void) const {
    set<VariablePiece*, VariableGroup::PieceCompareByOffset>::const_iterator iter;

    for (iter = group->pieceSet.begin(); iter != group->pieceSet.end(); ++iter)
        (*iter)->high->highflags |= (HighVariable::intersectdirty | HighVariable::extendcoverdirty);
}

void VariablePiece::markExtendCoverDirty(void) const {
    if ((high->highflags & HighVariable::intersectdirty) != 0)
        return; // intersection list itself is dirty, extended covers will be recomputed anyway
    for (int4 i = 0; i < intersection.size(); ++i) {
        intersection[i]->high->highflags |= HighVariable::extendcoverdirty;
    }
    high->highflags |= HighVariable::extendcoverdirty;
}

/// Compute list of exactly the HighVariable pieces that intersect with \b this.
void VariablePiece::updateIntersections(void) const {
    if ((high->highflags & HighVariable::intersectdirty) == 0)
        return;
    set<VariablePiece*, VariableGroup::PieceCompareByOffset>::const_iterator iter;

    int4 endOffset = groupOffset + size;
    intersection.clear();
    for (iter = group->pieceSet.begin(); iter != group->pieceSet.end(); ++iter) {
        VariablePiece* otherPiece = *iter;
        if (otherPiece == this)
            continue;
        if (endOffset <= otherPiece->groupOffset)
            continue;
        int4 otherEndOffset = otherPiece->groupOffset + otherPiece->size;
        if (groupOffset >= otherEndOffset)
            continue;
        intersection.push_back(otherPiece);
    }
    high->highflags &= ~(uint4)HighVariable::intersectdirty;
}

/// Union internal covers of all pieces intersecting with \b this.
void VariablePiece::updateCover(void) const {
    if ((high->highflags & (HighVariable::coverdirty | HighVariable::extendcoverdirty)) == 0)
        return;
    high->updateInternalCover();
    cover = high->internalCover;
    for (int4 i = 0; i < intersection.size(); ++i) {
        const HighVariable* high = intersection[i]->high;
        high->updateInternalCover();
        cover.merge(high->internalCover);
    }
    high->highflags &= ~(uint4)HighVariable::extendcoverdirty;
}

/// If there are no remaining references to the old VariableGroup it is deleted.
/// \param newGroup is the new VariableGroup to transfer \b this to
void VariablePiece::transferGroup(VariableGroup* newGroup) {
    group->removePiece(this);
    if (group->empty())
        delete group;
    newGroup->addPiece(this);
}

/// Combine the VariableGroup associated \b this and the given other VariablePiece into one group.
/// Offsets are adjusted so that \b this and the other VariablePiece have the same offset.
/// Combining in this way requires pieces of the same size and offset to be merged. This
/// method does not do the merging but passes back a list of HighVariable pairs that need to be merged.
/// The first element in the pair will have its VariablePiece in the new group, and the second element
/// will have its VariablePiece freed in preparation for the merge.
/// \param op2 is the given other VariablePiece
/// \param mergePairs passes back the collection of HighVariable pairs that must be merged
void VariablePiece::mergeGroups(VariablePiece* op2, vector<HighVariable*>& mergePairs) {
    int4 diff = groupOffset - op2->groupOffset; // Add to op2, or subtract from this
    if (diff > 0)
        op2->group->adjustOffsets(diff);
    else if (diff < 0)
        group->adjustOffsets(-diff);
    set<VariablePiece*, VariableGroup::PieceCompareByOffset>::iterator iter = op2->group->pieceSet.begin();
    set<VariablePiece*, VariableGroup::PieceCompareByOffset>::iterator enditer = op2->group->pieceSet.end();
    while (iter != enditer) {
        VariablePiece* piece = *iter;
        ++iter;
        set<VariablePiece*, VariableGroup::PieceCompareByOffset>::iterator matchiter = group->pieceSet.find(piece);
        if (matchiter != group->pieceSet.end()) {
            mergePairs.push_back((*matchiter)->high);
            mergePairs.push_back(piece->high);
            piece->high->piece = (VariablePiece*)0; // Detach HighVariable from its original VariablePiece
            delete piece;
        } else
            piece->transferGroup(group);
    }
}

/// The new instance starts off with no associate Symbol and all properties marked as \e dirty.
/// \param vn is the single Varnode member
HighVariable::HighVariable(Varnode* vn) {
    numMergeClasses = 1;
    highflags = flagsdirty | namerepdirty | typedirty | coverdirty;
    flags = 0;
    type = (Datatype*)0;
    piece = (VariablePiece*)0;
    symbol = (Symbol*)0;
    nameRepresentative = (Varnode*)0;
    symboloffset = -1;
    inst.push_back(vn);
    vn->setHigh(this, numMergeClasses - 1);
    if (vn->getSymbolEntry() != (SymbolEntry*)0)
        setSymbol(vn);
}

HighVariable::~HighVariable(void) {
    if (piece != (VariablePiece*)0)
        delete piece;
}

/// The given Varnode \b must be a member and \b must have a non-null SymbolEntry
void HighVariable::setSymbol(Varnode* vn) const {
    SymbolEntry* entry = vn->getSymbolEntry();
    if (symbol != (Symbol*)0 && symbol != entry->getSymbol()) {
        if ((highflags & symboldirty) == 0) {
            ostringstream s;
            s << "Symbols \"" << symbol->getName() << "\" and \"" << entry->getSymbol()->getName();
            s << "\" assigned to the same variable";
            throw LowlevelError(s.str());
        }
    }
    symbol = entry->getSymbol();
    if (vn->isProtoPartial() && piece != (VariablePiece*)0) {
        symboloffset = piece->getOffset() + piece->getGroup()->getSymbolOffset();
    } else if (entry->isDynamic()) // Dynamic symbols (that aren't partials) match whole variable
        symboloffset = -1;
    else if (symbol->getCategory() == Symbol::equate)
        symboloffset = -1; // For equates, we don't care about size
    else if (symbol->getType()->getSize() == vn->getSize() && ((MapEntry*)entry)->getAddr() == vn->getAddr() &&
             !entry->isPiece())
        symboloffset = -1; // A matching entry
    else {
        symboloffset = vn->getAddr().overlapJoin(0, ((MapEntry*)entry)->getAddr(), symbol->getType()->getSize()) +
                       entry->getOffset();
    }

    if (type != (Datatype*)0 && type->getMetatype() == TYPE_PARTIALUNION)
        highflags |= typedirty;
    highflags &= ~((uint4)symboldirty); // We are no longer dirty
}

/// Link information to \b this from a Symbol that is not attached to a member Varnode.
/// This only works for a HighVariable with a constant member Varnode.  This used when there
/// is a constant address reference to the Symbol and the Varnode holds the reference, not
/// the actual value of the Symbol.
/// \param sym is the given Symbol to attach
/// \param off is the byte offset into the Symbol of the reference
void HighVariable::setSymbolReference(Symbol* sym, int4 off) {
    symbol = sym;
    symboloffset = off;
    highflags &= ~((uint4)symboldirty);
}

void HighVariable::transferPiece(HighVariable* tv2) {
    piece = tv2->piece;
    tv2->piece = (VariablePiece*)0;
    piece->setHigh(this);
    highflags |= (tv2->highflags & (intersectdirty | extendcoverdirty));
    tv2->highflags &= ~(uint4)(intersectdirty | extendcoverdirty);
}

/// Except in specific circumstances, convert \b type into its stripped form.
void HighVariable::stripType(void) const {
    if (!type->hasStripped())
        return;
    type_metatype meta = type->getMetatype();
    if (meta == TYPE_PARTIALUNION || meta == TYPE_PARTIALSTRUCT) {
        if (symbol != (Symbol*)0 && symboloffset != -1) { // If there is a bigger backing symbol
            type_metatype submeta = symbol->getType()->getMetatype();
            if (submeta == TYPE_STRUCT || submeta == TYPE_UNION || submeta == TYPE_ARRAY)
                return; // Don't strip the partial
        }
    } else if (type->isEnumType()) {
        if (inst.size() == 1 && inst[0]->isConstant()) // Only preserve partial enum on a constant
            return;
    }
    type = type->getStripped();
}

/// Only update if the cover is marked as \e dirty.
/// Merge the covers of all Varnode instances.
void HighVariable::updateInternalCover(void) const {
    if ((highflags & coverdirty) != 0) {
        internalCover.clear();
        if (inst[0]->hasCover()) {
            for (int4 i = 0; i < inst.size(); ++i)
                internalCover.merge(*inst[i]->getCover());
        }
        highflags &= ~coverdirty;
    }
}

/// This is \b only called by the Merge class which knows when to call it properly.
void HighVariable::updateCover(void) const {
    if (piece == (VariablePiece*)0)
        updateInternalCover();
    else {
        piece->updateIntersections();
        piece->updateCover();
    }
}

/// Only update if flags are marked as \e dirty.
/// Generally if any member Varnode possesses the property, \b this HighVariable should
/// inherit it.  The Varnode::typelock field is not set here, but in updateType().
void HighVariable::updateFlags(void) const {
    if ((highflags & flagsdirty) == 0)
        return; // flags are up to date

    vector<Varnode*>::const_iterator iter;
    uint4 fl = 0;

    for (iter = inst.begin(); iter != inst.end(); ++iter)
        fl |= (*iter)->getFlags();

    // Keep these flags
    flags &= (Varnode::mark | Varnode::typelock);
    // Update all but these
    flags |= fl & ~(Varnode::mark | Varnode::directwrite | Varnode::typelock);
    highflags &= ~flagsdirty; // Clear the dirty flag
}

/// Find the member Varnode with the most \e specialized data-type, handling \e bool specially.
/// Boolean data-types are \e specialized in the data-type lattice, but not all byte values are boolean values.
/// Within the Varnode/PcodeOp tree, the \e bool data-type can only propagate to a Varnode if it is verified to
/// only take the boolean values 0 and 1. Since the data-type representative represents the type of all
/// instances, if any instance is not boolean, then the HighVariable cannot be boolean, even though \e bool
/// is more specialized. This method uses Datatype::typeOrderBool() to implement the special handling.
/// \return the representative member
Varnode* HighVariable::getTypeRepresentative(void) const {
    vector<Varnode*>::const_iterator iter;
    Varnode *vn, *rep;

    iter = inst.begin();
    rep = *iter;
    ++iter;
    for (; iter != inst.end(); ++iter) {
        vn = *iter;
        if (rep->isTypeLock() != vn->isTypeLock()) {
            if (vn->isTypeLock())
                rep = vn;
        } else if (0 > vn->getType()->typeOrderFormal(*rep->getType()))
            rep = vn;
    }
    return rep;
}

/// Only update if the data-type is marked as \e dirty.
/// Get the most locked, most specific data-type from member Varnode objects.
void HighVariable::updateType(void) const {
    Varnode* vn;

    if ((highflags & typedirty) == 0)
        return;              // Type is up to date
    highflags &= ~typedirty; // Mark type as clean
    if ((highflags & type_finalized) != 0)
        return; // Type has been finalized
    vn = getTypeRepresentative();

    type = vn->getType();
    stripType();
    // Update lock flags
    flags &= ~Varnode::typelock;
    if (vn->isTypeLock())
        flags |= Varnode::typelock;
}

void HighVariable::updateSymbol(void) const {
    if ((highflags & symboldirty) == 0)
        return; // flags are up to date
    highflags &= ~((uint4)symboldirty);
    vector<Varnode*>::const_iterator iter;
    symbol = (Symbol*)0;

    for (iter = inst.begin(); iter != inst.end(); ++iter) {
        Varnode* vn = *iter;
        if (vn->getSymbolEntry() != (SymbolEntry*)0) {
            setSymbol(vn);
            return;
        }
    }
}

/// Compare two Varnode objects based just on their storage address
/// \param a is the first Varnode to compare
/// \param b is the second Varnode
/// \return \b true if the first Varnode should be ordered before the second
bool HighVariable::compareJustLoc(const Varnode* a, const Varnode* b) {
    return (a->getAddr() < b->getAddr());
}

/// Given two Varnode (members), sort them based on naming properties:
///  - A Varnode with an assigned name is preferred
///  - An \e unaffected Varnode is preferred
///  - A global Varnode is preferred
///  - An \e input Varnode is preferred
///  - An \e address \e tied Varnode is preferred
///  - A non-temporary Varnode is preferred
///  - A written Varnode is preferred
///  - An earlier Varnode is preferred
///
/// \return \b true if the second Varnode's name would override the first's
bool HighVariable::compareName(Varnode* vn1, Varnode* vn2) {
    if (vn1->isNameLock())
        return false; // Check for namelocks
    if (vn2->isNameLock())
        return true;

    if (vn1->isUnaffected() != vn2->isUnaffected()) // Prefer unaffected
        return vn2->isUnaffected();
    if (vn1->isPersist() != vn2->isPersist()) // Prefer persistent
        return vn2->isPersist();
    if (vn1->isInput() != vn2->isInput()) // Prefer an input
        return vn2->isInput();
    if (vn1->isAddrTied() != vn2->isAddrTied()) // Prefer address tied
        return vn2->isAddrTied();
    if (vn1->isProtoPartial() != vn2->isProtoPartial()) // Prefer pieces
        return vn2->isProtoPartial();

    // Prefer NOT internal
    if ((vn1->getSpace()->getType() != IPTR_INTERNAL) && (vn2->getSpace()->getType() == IPTR_INTERNAL))
        return false;
    if ((vn1->getSpace()->getType() == IPTR_INTERNAL) && (vn2->getSpace()->getType() != IPTR_INTERNAL))
        return true;
    if (vn1->isWritten() != vn2->isWritten()) // Prefer written
        return vn2->isWritten();
    if (!vn1->isWritten())
        return false;
    // Prefer earlier
    if (vn1->getDef()->getTime() != vn2->getDef()->getTime())
        return (vn2->getDef()->getTime() < vn1->getDef()->getTime());
    return false;
}

/// Members are scored based the properties that are most dominating in choosing a name.
/// \return the highest scoring Varnode member
Varnode* HighVariable::getNameRepresentative(void) const {
    if ((highflags & namerepdirty) == 0)
        return nameRepresentative; // Name representative is up to date
    highflags &= ~namerepdirty;

    vector<Varnode*>::const_iterator iter;
    Varnode* vn;

    iter = inst.begin();
    nameRepresentative = *iter;
    ++iter;
    for (; iter != inst.end(); ++iter) {
        vn = *iter;
        if (compareName(nameRepresentative, vn))
            nameRepresentative = vn;
    }
    return nameRepresentative;
}

/// Search for the given Varnode and cut it out of the list, marking all properties as \e dirty.
/// \param vn is the given Varnode member to remove
void HighVariable::remove(Varnode* vn) {
    vector<Varnode*>::iterator iter;

    iter = lower_bound(inst.begin(), inst.end(), vn, compareJustLoc);
    for (; iter != inst.end(); ++iter) {
        if (*iter == vn) {
            inst.erase(iter);
            highflags |= (flagsdirty | namerepdirty | coverdirty | typedirty);
            if (vn->getSymbolEntry() != (SymbolEntry*)0)
                highflags |= symboldirty;
            if (piece != (VariablePiece*)0)
                piece->markExtendCoverDirty();
            return;
        }
    }
}

/// \b this is assigned directly to the Varnode, losing any reference to a previous HighVariable,
/// so the caller must take this into account.
/// \param newvn is the Varnode to add to \b this
/// \param mergeGroup is the group to associate with this merge
void HighVariable::insert(Varnode* newvn, int2 mergeGroup) {
    vector<Varnode*>::iterator iter;
    iter = lower_bound(inst.begin(), inst.end(), newvn, compareJustLoc);
    inst.insert(iter, newvn);
    newvn->setHigh(this, mergeGroup);
}

/// Assuming there is a Symbol attached to \b this, run through the Varnode members
/// until we find one with a SymbolEntry corresponding to the Symbol and return it.
/// \return the SymbolEntry that mapped the Symbol to \b this or null if no Symbol is attached
SymbolEntry* HighVariable::getSymbolEntry(void) const {
    for (int4 i = 0; i < inst.size(); ++i) {
        SymbolEntry* entry = inst[i]->getSymbolEntry();
        if (entry != (SymbolEntry*)0 && entry->getSymbol() == symbol)
            return entry;
    }
    return (SymbolEntry*)0;
}

/// If there is an associated Symbol, its data-type (or the appropriate piece) is assigned
/// to \b this. The dirtying mechanism is disabled so that data-type cannot change.
/// \param typeFactory is the factory used to construct any required piece
void HighVariable::finalizeDatatype(TypeFactory* typeFactory) {
    if (symbol == (Symbol*)0)
        return;
    Datatype* cur = symbol->getType();
    int4 off = symboloffset;
    if (off < 0)
        off = 0;
    int4 sz = inst[0]->getSize();
    Datatype* tp = typeFactory->getExactPiece(cur, off, sz);
    if (tp == (Datatype*)0 || tp->getMetatype() == TYPE_UNKNOWN)
        return;
    type = tp;
    stripType();
    highflags |= type_finalized;
}

/// If one of the HighVariables is already in a group, the other HighVariable is added to this group.
/// \param off is the relative byte offset of \b this with the other HighVariable
/// \param hi2 is the other HighVariable
void HighVariable::groupWith(int4 off, HighVariable* hi2) {
    if (piece == (VariablePiece*)0 && hi2->piece == (VariablePiece*)0) {
        hi2->piece = new VariablePiece(hi2, 0);
        piece = new VariablePiece(this, off, hi2);
        hi2->piece->markIntersectionDirty();
        return;
    }
    if (piece == (VariablePiece*)0) {
        if ((hi2->highflags & intersectdirty) == 0)
            hi2->piece->markIntersectionDirty();
        highflags |= intersectdirty | extendcoverdirty;
        off += hi2->piece->getOffset();
        piece = new VariablePiece(this, off, hi2);
    } else if (hi2->piece == (VariablePiece*)0) {
        int4 hi2Off = piece->getOffset() - off;
        if (hi2Off < 0) {
            piece->getGroup()->adjustOffsets(-hi2Off);
            hi2Off = 0;
        }
        if ((highflags & intersectdirty) == 0)
            piece->markIntersectionDirty();
        hi2->highflags |= intersectdirty | extendcoverdirty;
        hi2->piece = new VariablePiece(hi2, hi2Off, this);
    } else {
        int4 offDiff = hi2->piece->getOffset() + off - piece->getOffset();
        if (offDiff != 0)
            piece->getGroup()->adjustOffsets(offDiff);
        hi2->piece->getGroup()->combineGroups(piece->getGroup());
        hi2->piece->markIntersectionDirty();
    }
}

/// If \b this is part of a larger group and has had its \b symboloffset set, it can be used
/// to calculate the \b symboloffset of other HighVariables in the same group, by writing it
/// to the common VariableGroup object.
void HighVariable::establishGroupSymbolOffset(void) {
    VariableGroup* group = piece->getGroup();
    int4 off = symboloffset;
    if (off < 0)
        off = 0;
    off -= piece->getOffset();
    if (off < 0)
        throw LowlevelError("Symbol offset is incompatible with VariableGroup");
    group->setSymbolOffset(off);
}

/// The lists of members are merged and the other HighVariable is deleted.
/// \param tv2 is the other HighVariable to merge into \b this
/// \param isspeculative is \b true to keep the new members in separate \e merge classes
void HighVariable::mergeInternal(HighVariable* tv2, bool isspeculative) {
    int4 i;

    highflags |= (flagsdirty | namerepdirty | typedirty);
    if (tv2->symbol != (Symbol*)0) { // Check if we inherit a Symbol
        if ((tv2->highflags & symboldirty) == 0) {
            symbol = tv2->symbol; // Overwrite our Symbol (assume it is the same)
            symboloffset = tv2->symboloffset;
            highflags &= ~((uint4)symboldirty); // Mark that we are not symbol dirty
        }
    }

    if (isspeculative) {
        for (i = 0; i < tv2->inst.size(); ++i) {
            Varnode* vn = tv2->inst[i];
            vn->setHigh(this, vn->getMergeGroup() + numMergeClasses);
        }
        numMergeClasses += tv2->numMergeClasses;
    } else {
        if ((numMergeClasses != 1) || (tv2->numMergeClasses != 1))
            throw LowlevelError("Making a non-speculative merge after speculative merges have occurred");
        for (i = 0; i < tv2->inst.size(); ++i) {
            Varnode* vn = tv2->inst[i];
            vn->setHigh(this, vn->getMergeGroup());
        }
    }
    vector<Varnode*> instcopy(inst);
    inst.resize(inst.size() + tv2->inst.size(), (Varnode*)0);
    std::merge(instcopy.begin(), instcopy.end(), tv2->inst.begin(), tv2->inst.end(), inst.begin(), compareJustLoc);
    tv2->inst.clear();

    if (((highflags & coverdirty) == 0) && ((tv2->highflags & coverdirty) == 0))
        internalCover.merge(tv2->internalCover);
    else
        highflags |= coverdirty;

    delete tv2;
}

/// The HighVariables are merged internally as with mergeInternal.  If \b this is part of a VariableGroup,
/// extended covers of the group may be affected.  If both HighVariables are part of separate groups,
/// the groups are combined into one, which may induce additional HighVariable pairs within the group to be merged.
/// In all cases, the other HighVariable is deleted.
/// \param tv2 is the other HighVariable to merge into \b this
/// \param testCache if non-null is a cache of intersection tests that must be updated to reflect the merge
/// \param isspeculative is \b true to keep the new members in separate \e merge classes
void HighVariable::merge(HighVariable* tv2, HighIntersectTest* testCache, bool isspeculative) {
    if (tv2 == this)
        return;

    if (testCache != (HighIntersectTest*)0)
        testCache->moveIntersectTests(this, tv2);
    if (piece == (VariablePiece*)0 && tv2->piece == (VariablePiece*)0) {
        mergeInternal(tv2, isspeculative);
        return;
    }
    if (tv2->piece == (VariablePiece*)0) {
        // Keep group that this is already in
        piece->markExtendCoverDirty();
        mergeInternal(tv2, isspeculative);
        return;
    }
    if (piece == (VariablePiece*)0) {
        // Move ownership of the VariablePiece object from the HighVariable that will be freed
        transferPiece(tv2);
        piece->markExtendCoverDirty();
        mergeInternal(tv2, isspeculative);
        return;
    }
    // Reaching here both HighVariables are part of a group
    if (isspeculative)
        throw LowlevelError("Trying speculatively merge variables in separate groups");
    vector<HighVariable*> mergePairs;
    piece->mergeGroups(tv2->piece, mergePairs);
    for (int4 i = 0; i < mergePairs.size(); i += 2) {
        HighVariable* high1 = mergePairs[i];
        HighVariable* high2 = mergePairs[i + 1];
        if (testCache != (HighIntersectTest*)0)
            testCache->moveIntersectTests(high1, high2);
        high1->mergeInternal(high2, isspeculative);
    }
    piece->markIntersectionDirty();
}

/// All Varnode objects are assigned a HighVariable, including those that don't get names like
/// indirect variables, constants, and annotations.  Determine if \b this, as inherited from its
/// member Varnodes, can have a name.
/// \return \b true if \b this can have a name
bool HighVariable::hasName(void) const {
    bool indirectonly = true;
    for (int4 i = 0; i < inst.size(); ++i) {
        Varnode* vn = inst[i];
        if (!vn->hasCover()) {
            if (inst.size() > 1)
                throw LowlevelError("Non-coverable varnode has been merged");
            return false;
        }
        if (vn->isImplied()) {
            if (inst.size() > 1)
                throw LowlevelError("Implied varnode has been merged");
            return false;
        }
        if (!vn->isIndirectOnly())
            indirectonly = false;
    }
    if (isUnaffected()) {
        if (!isInput())
            return false;
        if (indirectonly)
            return false;
        Varnode* vn = getInputVarnode();
        if (!vn->isIllegalInput()) { // A leftover unaff illegal input gets named
            if (vn->isSpacebase())   // A legal input, unaff, gets named
                return false;        // Unless it is the stackpointer
        }
    }
    return true;
}

/// This should only be called if isAddrTied() returns \b true. If there is no address tied
/// member, this will throw an exception.
/// \return the first address tied member
Varnode* HighVariable::getTiedVarnode(void) const {
    int4 i;

    for (i = 0; i < inst.size(); ++i)
        if (inst[i]->isAddrTied())
            return inst[i];

    throw LowlevelError("Could not find address-tied varnode");
}

/// This should only be called if isInput() returns \b true. If there is no input
/// member, this will throw an exception.
/// \return the input Varnode member
Varnode* HighVariable::getInputVarnode(void) const {
    for (int4 i = 0; i < inst.size(); ++i)
        if (inst[i]->isInput())
            return inst[i];
    throw LowlevelError("Could not find input varnode");
}

/// This is generally used for debug purposes.
/// \param s is the output stream
void HighVariable::printInfo(ostream& s) const {
    vector<Varnode*>::const_iterator viter;
    Varnode* vn;

    updateType();
    if (symbol == (Symbol*)0) {
        s << "Variable: UNNAMED" << endl;
    } else {
        s << "Variable: " << symbol->getName();
        if (symboloffset != -1)
            s << "(partial)";
        s << endl;
    }
    s << "Type: ";
    type->printRaw(s);
    s << "\n\n";

    for (viter = inst.begin(); viter != inst.end(); ++viter) {
        vn = *viter;
        s << dec << vn->getMergeGroup() << ": ";
        vn->printInfo(s);
    }
}

/// Find the index, for use with getInstance(), that will retrieve the given Varnode member
/// \param vn is the given Varnode member
/// \return the index of the member or -1 if it is not a member
int4 HighVariable::instanceIndex(const Varnode* vn) const {
    int4 i;

    for (i = 0; i < inst.size(); ++i)
        if (inst[i] == vn)
            return i;

    return -1;
}

/// \param encoder is the stream encoder
void HighVariable::encode(Encoder& encoder) const {
    Varnode* vn = getNameRepresentative(); // Get representative varnode
    encoder.openElement(ELEM_HIGH);
    encoder.writeUnsignedInteger(ATTRIB_REPREF, vn->getCreateIndex());
    if (isSpacebase() || isImplied()) // This is a special variable
        encoder.writeString(ATTRIB_CLASS, "other");
    else if (isPersist() && isAddrTied()) // Global variable
        encoder.writeString(ATTRIB_CLASS, "global");
    else if (isConstant())
        encoder.writeString(ATTRIB_CLASS, "constant");
    else if (!isPersist() && (symbol != (Symbol*)0)) {
        if (symbol->getCategory() == Symbol::function_parameter)
            encoder.writeString(ATTRIB_CLASS, "param");
        else if (symbol->getScope()->isGlobal())
            encoder.writeString(ATTRIB_CLASS, "global");
        else
            encoder.writeString(ATTRIB_CLASS, "local");
    } else {
        encoder.writeString(ATTRIB_CLASS, "other");
    }
    if (isTypeLock())
        encoder.writeBool(ATTRIB_TYPELOCK, true);
    if (symbol != (Symbol*)0) {
        encoder.writeUnsignedInteger(ATTRIB_SYMREF, symbol->getId());
        if (symboloffset >= 0)
            encoder.writeSignedInteger(ATTRIB_OFFSET, symboloffset);
    }
    getType()->encodeRef(encoder);
    for (int4 j = 0; j < inst.size(); ++j) {
        encoder.openElement(ELEM_ADDR);
        encoder.writeUnsignedInteger(ATTRIB_REF, inst[j]->getCreateIndex());
        encoder.closeElement(ELEM_ADDR);
    }
    encoder.closeElement(ELEM_HIGH);
}

/// Given a Varnode at the root of an expression, we collect all the \e explicit HighVariables
/// involved in the expression.  This should only be run after \e explicit and \e implicit
/// properties have been computed on Varnodes.  The expression is traced back from the root
/// until explicit Varnodes are encountered; then their HighVariable is marked and added to the list.
/// The routine returns a value based on PcodeOps encountered in the expression:
///   - 1 for call instructions
///   - 2 for LOAD instructions
///   - 3 for both call and LOAD
///   - 0 for no calls or LOADS
///
/// \param vn is the given root Varnode of the expression
/// \param highList will hold the collected HighVariables
/// \return a value based on call and LOAD instructions in the expression
int4 HighVariable::markExpression(Varnode* vn, vector<HighVariable*>& highList) {
    HighVariable* high = vn->getHigh();
    high->setMark();
    highList.push_back(high);
    int4 retVal = 0;
    if (!vn->isWritten())
        return retVal;

    vector<PcodeOpNode> path;
    PcodeOp* op = vn->getDef();
    if (op->isCall())
        retVal |= 1;
    if (op->code() == CPUI_LOAD)
        retVal |= 2;
    path.push_back(PcodeOpNode(op, 0));
    while (!path.empty()) {
        PcodeOpNode& node(path.back());
        if (node.op->numInput() <= node.slot) {
            path.pop_back();
            continue;
        }
        Varnode* curVn = node.op->getIn(node.slot);
        node.slot += 1;
        if (curVn->isAnnotation())
            continue;
        if (curVn->isExplicit()) {
            high = curVn->getHigh();
            if (high->isMark())
                continue; // Already in the list
            high->setMark();
            highList.push_back(high);
            continue; // Truncate at explicit
        }
        if (!curVn->isWritten())
            continue;
        op = curVn->getDef();
        if (op->isCall())
            retVal |= 1;
        if (op->code() == CPUI_LOAD)
            retVal |= 2;
        path.push_back(PcodeOpNode(curVn->getDef(), 0));
    }
    return retVal;
}

#ifdef MERGEMULTI_DEBUG
/// \brief Check that there are no internal Cover intersections within \b this
///
/// Look for any pair of Varnodes whose covers intersect, but they are not
/// COPY shadows.  Throw an exception in this case.
void HighVariable::verifyCover(void) const {
    Cover accumCover;

    for (int4 i = 0; i < inst.size(); ++i) {
        Varnode* vn = inst[i];
        if (accumCover.intersect(*vn->getCover()) == 2) {
            for (int4 j = 0; j < i; ++j) {
                Varnode* otherVn = inst[j];
                if (otherVn->getCover()->intersect(*vn->getCover()) == 2) {
                    if (!otherVn->copyShadow(vn))
                        throw LowlevelError("HighVariable has internal intersection");
                }
            }
        }
        accumCover.merge(*vn->getCover());
    }
}
#endif

/// \brief Gather Varnode instances of the given HighVariable that intersect a cover on a specific block
///
/// \param a is the given HighVariable
/// \param blk is the specific block number
/// \param cover is the Cover to test for intersection
/// \param res will hold the resulting intersecting Varnodes
void HighIntersectTest::gatherBlockVarnodes(HighVariable* a, int4 blk, const Cover& cover, vector<Varnode*>& res) {
    for (int4 i = 0; i < a->numInstances(); ++i) {
        Varnode* vn = a->getInstance(i);
        if (1 < vn->getCover()->intersectByBlock(blk, cover))
            res.push_back(vn);
    }
}

/// \brief Test instances of a the given HighVariable for intersection on a specific block with a cover
///
/// A list of Varnodes has already been determined to intersect on the block.  For an instance that does as
/// well, a final test of copy shadowing is performed with the Varnode list.  If there is no shadowing,
/// a merging intersection has been found and \b true is returned.
/// \param a is the given HighVariable
/// \param blk is the specific block number
/// \param cover is the Cover to test for intersection
/// \param relOff is the relative byte offset of the HighVariable to the Varnodes
/// \param blist is the list of Varnodes for copy shadow testing
/// \return \b true if there is an intersection preventing merging
bool HighIntersectTest::testBlockIntersection(HighVariable* a, int4 blk, const Cover& cover, int4 relOff,
                                              const vector<Varnode*>& blist) {
    for (int4 i = 0; i < a->numInstances(); ++i) {
        Varnode* vn = a->getInstance(i);
        if (2 > vn->getCover()->intersectByBlock(blk, cover))
            continue;
        for (int4 j = 0; j < blist.size(); ++j) {
            Varnode* vn2 = blist[j];
            if (1 < vn2->getCover()->intersectByBlock(blk, *vn->getCover())) {
                if (vn->getSize() == vn2->getSize()) {
                    if (!vn->copyShadow(vn2))
                        return true;
                } else {
                    if (!vn->partialCopyShadow(vn2, relOff))
                        return true;
                }
            }
        }
    }
    return false;
}

/// \brief Test if two HighVariables intersect on a given BlockBasic
///
/// Intersections are checked only on the specified block.
/// \param a is the first HighVariable
/// \param b is the second HighVariable
/// \param blk is the index of the BlockBasic on which to test intersection
/// \return \b true if an intersection occurs in the specified block
bool HighIntersectTest::blockIntersection(HighVariable* a, HighVariable* b, int4 blk) {
    vector<Varnode*> blist;

    const Cover& aCover(a->getCover());
    const Cover& bCover(b->getCover());
    gatherBlockVarnodes(b, blk, aCover, blist);
    if (testBlockIntersection(a, blk, bCover, 0, blist))
        return true;
    if (a->piece != (VariablePiece*)0) {
        int4 baseOff = a->piece->getOffset();
        for (int4 i = 0; i < a->piece->numIntersection(); ++i) {
            const VariablePiece* interPiece = a->piece->getIntersection(i);
            int4 off = interPiece->getOffset() - baseOff;
            if (testBlockIntersection(interPiece->getHigh(), blk, bCover, off, blist))
                return true;
        }
    }
    if (b->piece != (VariablePiece*)0) {
        int4 bBaseOff = b->piece->getOffset();
        for (int4 i = 0; i < b->piece->numIntersection(); ++i) {
            blist.clear();
            const VariablePiece* bPiece = b->piece->getIntersection(i);
            int4 bOff = bPiece->getOffset() - bBaseOff;
            gatherBlockVarnodes(bPiece->getHigh(), blk, aCover, blist);
            if (testBlockIntersection(a, blk, bCover, -bOff, blist))
                return true;
            if (a->piece != (VariablePiece*)0) {
                int4 baseOff = a->piece->getOffset();
                for (int4 j = 0; j < a->piece->numIntersection(); ++j) {
                    const VariablePiece* interPiece = a->piece->getIntersection(j);
                    int4 off = (interPiece->getOffset() - baseOff) - bOff;
                    if (off > 0 && off >= bPiece->getSize())
                        continue; // Do a piece and b piece intersect at all
                    if (off < 0 && -off >= interPiece->getSize())
                        continue;
                    if (testBlockIntersection(interPiece->getHigh(), blk, bCover, off, blist))
                        return true;
                }
            }
        }
    }
    return false;
}

/// All tests for pairs where either the first or second HighVariable matches the given one
/// are removed.
/// \param high is the given HighVariable to purge
void HighIntersectTest::purgeHigh(HighVariable* high) {
    map<HighEdge, bool>::iterator iterfirst = highedgemap.lower_bound(HighEdge(high, (HighVariable*)0));
    map<HighEdge, bool>::iterator iterlast = highedgemap.lower_bound(HighEdge(high, (HighVariable*)~((uintp)0)));

    if (iterfirst == iterlast)
        return;
    --iterlast; // Move back 1 to prevent deleting under the iterator
    map<HighEdge, bool>::iterator iter;
    for (iter = iterfirst; iter != iterlast; ++iter)
        highedgemap.erase(HighEdge((*iter).first.b, (*iter).first.a));
    highedgemap.erase(HighEdge((*iter).first.b, (*iter).first.a));
    ++iterlast; // Restore original range (with possibly new open endpoint)

    highedgemap.erase(iterfirst, iterlast);
}

/// \brief Test if a given HighVariable might intersect an address tied HighVariable during a call
///
/// If an address tied Varnode has aliases, we need to consider it as \e in \e scope during
/// calls, even if the value is never read after the call.  In particular, another Varnode
/// that \e crosses the call is considered to be intersecting with the address tied Varnode.
/// This method tests whether the address tied HighVariable has aliases, then if so,
/// it tests if the given HighVariable intersects a call site.
/// \param tied is the address tied HighVariable
/// \param untied is the given HighVariable to consider for intersection
/// \return \b true if we consider the HighVariables to be intersecting
bool HighIntersectTest::testUntiedCallIntersection(HighVariable* tied, HighVariable* untied) {
    // If the address tied part is global, we do not need to test for crossings, as the
    // address forcing mechanism should act as a placeholder across calls
    if (tied->isPersist())
        return false;
    Varnode* vn = tied->getTiedVarnode();
    if (vn->hasNoLocalAlias())
        return false; // A local variable is only in scope if it has aliases
    if (!affectingOps.isPopulated())
        affectingOps.populate();
    return untied->getCover().intersect(affectingOps, vn);
}

/// \brief Translate any intersection tests for \e high2 into tests for \e high1
///
/// The two variables will be merged and \e high2, as an object, will be freed.
/// We update the cached intersection tests for \e high2 so that they will now apply to new merged \e high1
/// \param high1 is the variable object being kept
/// \param high2 is the variable object being eliminated
void HighIntersectTest::moveIntersectTests(HighVariable* high1, HighVariable* high2) {
    vector<HighVariable*> yesinter; // Highs that high2 intersects
    vector<HighVariable*> nointer;  // Highs that high2 does not intersect
    map<HighEdge, bool>::iterator iterfirst = highedgemap.lower_bound(HighEdge(high2, (HighVariable*)0));
    map<HighEdge, bool>::iterator iterlast = highedgemap.lower_bound(HighEdge(high2, (HighVariable*)~((uintp)0)));
    map<HighEdge, bool>::iterator iter;

    for (iter = iterfirst; iter != iterlast; ++iter) {
        HighVariable* b = (*iter).first.b;
        if (b == high1)
            continue;
        if ((*iter).second)        // Save all high2's intersections
            yesinter.push_back(b); // as they are still valid for the merge
        else {
            nointer.push_back(b);
            b->setMark(); // Mark that high2 did not intersect
        }
    }
    // Do a purge of all high2's tests
    if (iterfirst != iterlast) { // Delete all the high2 tests
        --iterlast;              // Move back 1 to prevent deleting under the iterator
        for (iter = iterfirst; iter != iterlast; ++iter)
            highedgemap.erase(HighEdge((*iter).first.b, (*iter).first.a));
        highedgemap.erase(HighEdge((*iter).first.b, (*iter).first.a));
        ++iterlast; // Restore original range (with possibly new open endpoint)

        highedgemap.erase(iterfirst, iterlast);
    }

    iter = highedgemap.lower_bound(HighEdge(high1, (HighVariable*)0));
    while ((iter != highedgemap.end()) && ((*iter).first.a == high1)) {
        if (!(*iter).second) {                // If test is intersection==false
            if (!(*iter).first.b->isMark()) { // and there was no test with high2
                // Delete both edges of the test
                highedgemap.erase(HighEdge((*iter).first.b, (*iter).first.a));
                highedgemap.erase(iter++);
            } else
                ++iter;
        } else // Keep any intersection==true tests
            ++iter;
    }
    vector<HighVariable*>::iterator titer;
    for (titer = nointer.begin(); titer != nointer.end(); ++titer)
        (*titer)->clearMark();

    // Reinsert high2's intersection==true tests for high1 now
    for (titer = yesinter.begin(); titer != yesinter.end(); ++titer) {
        highedgemap[HighEdge(high1, *titer)] = true;
        highedgemap[HighEdge(*titer, high1)] = true;
    }
}

/// As manipulations are made, Cover information gets out of date. A \e dirty flag is used to
/// indicate a particular HighVariable Cover is out-of-date.  This routine checks the \e dirty
/// flag and updates the Cover information if it is set.
/// \param a is the HighVariable to update
/// \return \b true if the HighVariable was not originally dirty
bool HighIntersectTest::updateHigh(HighVariable* a) {
    if (!a->isCoverDirty())
        return true;

    a->updateCover();
    purgeHigh(a);
    return false;
}

/// \brief Test the intersection of two HighVariables and cache the result
///
/// If the Covers of the two variables intersect, this routine returns \b true. To avoid
/// expensive computation on the Cover objects themselves, the test result associated with
/// the pair of HighVariables is cached.
/// \param a is the first HighVariable
/// \param b is the second HighVariable
/// \return \b true if the variables intersect
bool HighIntersectTest::intersection(HighVariable* a, HighVariable* b) {
    if (a == b)
        return false;
    bool ares = updateHigh(a);
    bool bres = updateHigh(b);
    if (ares && bres) { // If neither high was dirty
        map<HighEdge, bool>::iterator iter = highedgemap.find(HighEdge(a, b));
        if (iter != highedgemap.end()) // If previous test is present
            return (*iter).second;     // Use it
    }

    bool res = false;
    int4 blk;
    vector<int4> blockisect;
    a->getCover().intersectList(blockisect, b->getCover(), 2);
    for (blk = 0; blk < blockisect.size(); ++blk) {
        if (blockIntersection(a, b, blockisect[blk])) {
            res = true;
            break;
        }
    }
    if (!res) {
        bool aTied = a->isAddrTied();
        bool bTied = b->isAddrTied();
        if (aTied != bTied) { // If one variable is address tied and the other isn't
            if (aTied)
                res = testUntiedCallIntersection(a, b); // Test if the non-tied variable crosses any calls
            else
                res = testUntiedCallIntersection(b, a);
        }
    }
    highedgemap[HighEdge(a, b)] = res; // Cache the result
    highedgemap[HighEdge(b, a)] = res;
    return res;
}

} // namespace ghidra
