// Native decompiler pcode interface declarations and inline implementations.
export module recode.decompiler:pcode;
import std;
import :foundation;
import :serialization;
import :address;

export namespace ghidra {
// Converted declaration source: float_interface.cppm

/// \brief Encoding information for a single floating-point format
///
/// This class supports manipulation of a single floating-point encoding.
/// An encoding can be converted to and from the host format and
/// convenience methods allow p-code floating-point operations to be
/// performed on natively encoded operands.  This follows the IEEE754 standards.
class FloatFormat {
public:
    /// \brief The various classes of floating-point encodings
    enum floatclass {
        normalized = 0,  ///< A normal floating-point number
        infinity = 1,    ///< An encoding representing an infinite value
        zero = 2,        ///< An encoding of the value zero
        nan = 3,         ///< An invalid encoding, Not-a-Number
        denormalized = 4 ///< A denormalized encoding (for very small values)
    };

private:
    int4 size;                ///< Size of float in bytes (this format)
    int4 signbit_pos;         ///< Bit position of sign bit
    int4 frac_pos;            ///< (lowest) bit position of fractional part
    int4 frac_size;           ///< Number of bits in fractional part
    int4 exp_pos;             ///< (lowest) bit position of exponent
    int4 exp_size;            ///< Number of bits in exponent
    int4 bias;                ///< What to add to real exponent to get encoding
    int4 maxexponent;         ///< Maximum possible exponent
    int4 decimalMinPrecision; ///< Minimum decimal digits of precision guaranteed by the format
    int4 decimalMaxPrecision; ///< Maximum decimal digits of precision needed to uniquely represent value
    bool jbitimplied;         ///< Set to \b true if integer bit of 1 is assumed
    static double createFloat(bool sign, uintb signif,
                              int4 exp); ///< Create a double given sign, fractional, and exponent
    static floatclass extractExpSig(double x, bool* sgn, uintb* signif, int4* exp);
    static bool roundToNearestEven(uintb& signif, int4 lowbitpos);
    uintb setFractionalCode(uintb x, uintb code) const; ///< Set the fractional part of an encoded value
    uintb setSign(uintb x, bool sign) const;            ///< Set the sign bit of an encoded value
    uintb setExponentCode(uintb x, uintb code) const;   ///< Set the exponent of an encoded value
    uintb getZeroEncoding(bool sgn) const;              ///< Get an encoded zero value
    uintb getInfinityEncoding(bool sgn) const;          ///< Get an encoded infinite value
    uintb getNaNEncoding(bool sgn) const;               ///< Get an encoded NaN value
    void calcPrecision(void);                           ///< Calculate the decimal precision of this format
public:
    FloatFormat(int4 sz); ///< Construct default IEEE 754 standard settings
    int4 getSize(void) const {
        return size;
    } ///< Get the size of the encoding in bytes
    floatclass getClass(uintb encoding) const;                   ///< Get the class of an encoding
    double getHostFloat(uintb encoding, floatclass* type) const; ///< Convert an encoding into host's double
    uintb getEncoding(double host) const;                        ///< Convert host's double into \b this encoding
    uintb convertEncoding(uintb encoding,
                          const FloatFormat* formin) const; ///< Convert between two different formats

    uintb extractFractionalCode(uintb x) const; ///< Extract the fractional part of the encoding
    bool extractSign(uintb x) const;            ///< Extract the sign bit from the encoding
    int4 extractExponentCode(uintb x) const;    ///< Extract the exponent from the encoding
    int4 getExponent(uintb x) const {
        return extractExponentCode(x) - bias;
    } ///< Get the exponent of an encoding

    string printDecimal(double host, bool forcesci) const; ///< Print given value as a decimal string

    // Operations on floating point values

    uintb opEqual(uintb a, uintb b) const;                            ///< Equality comparison (==)
    uintb opNotEqual(uintb a, uintb b) const;                         ///< Inequality comparison (!=)
    uintb opLess(uintb a, uintb b) const;                             ///< Less-than comparison (<)
    uintb opLessEqual(uintb a, uintb b) const;                        ///< Less-than-or-equal comparison (<=)
    uintb opNan(uintb a) const;                                       ///< Test if Not-a-Number (NaN)
    uintb opAdd(uintb a, uintb b) const;                              ///< Addition (+)
    uintb opDiv(uintb a, uintb b) const;                              ///< Division (/)
    uintb opMult(uintb a, uintb b) const;                             ///< Multiplication (*)
    uintb opSub(uintb a, uintb b) const;                              ///< Subtraction (-)
    uintb opNeg(uintb a) const;                                       ///< Unary negate
    uintb opAbs(uintb a) const;                                       ///< Absolute value (abs)
    uintb opSqrt(uintb a) const;                                      ///< Square root (sqrt)
    uintb opTrunc(uintb a, int4 sizeout) const;                       ///< Convert floating-point to integer
    uintb opCeil(uintb a) const;                                      ///< Ceiling (ceil)
    uintb opFloor(uintb a) const;                                     ///< Floor (floor)
    uintb opRound(uintb a) const;                                     ///< Round
    uintb opInt2Float(uintb a, int4 sizein) const;                    ///< Convert integer to floating-point
    uintb opFloat2Float(uintb a, const FloatFormat& outformat) const; ///< Convert between floating-point precisions
};

// Converted declaration source: opbehavior_interface.cppm

class Translate; // Forward declaration

/// This exception is thrown when emulation evaluation of an operator fails for some reason.
/// This can be thrown for either forward or reverse emulation
struct EvaluationError : public LowlevelError {
    EvaluationError(const string& s) : LowlevelError(s) {} ///< Initialize the error with an explanatory string
};

/// \brief Class encapsulating the action/behavior of specific pcode opcodes
///
/// At the lowest level, a pcode op is one of a small set of opcodes that
/// operate on varnodes (address space, offset, size). Classes derived from
/// this base class encapsulate this basic behavior for each possible opcode.
/// These classes describe the most basic behaviors and include:
///    * uintb evaluateBinary(int4 sizeout,int4 sizein,uintb in1,uintb int2)
///    * uintb evaluateUnary(int4 sizeout,int4 sizein,uintb in1)
///    * uintb recoverInputBinary(int4 slot,int4 sizeout,uintb out,int4 sizein,uintb in)
///    * uintb recoverInputUnary(int4 sizeout,uintb out,int4 sizein)
class OpBehavior {
    OpCode opcode;  ///< the internal enumeration for pcode types
    bool isunary;   ///< true= use unary interfaces,  false = use binary
    bool isspecial; ///< Is op not a normal unary or binary op
public:
    OpBehavior(OpCode opc, bool isun); ///< A behavior constructor

    OpBehavior(OpCode opc, bool isun, bool isspec); ///< A special behavior constructor

    virtual ~OpBehavior(void) {}

    /// \brief Get the opcode for this pcode operation
    OpCode getOpcode(void) const;

    /// \brief Check if this is a special operator
    bool isSpecial(void) const;

    /// \brief Check if operator is unary
    bool isUnary(void) const;

    /// \brief Emulate the unary op-code on an input value
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;

    /// \brief Emulate the binary op-code on input values
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;

    /// \brief Emulate the ternary op-code on input values
    virtual uintb evaluateTernary(int4 sizeout, int4 sizein, uintb in1, uintb in2, uintb in3) const;

    /// \brief Reverse the binary op-code operation, recovering an input value
    virtual uintb recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const;

    /// \brief Reverse the unary op-code operation, recovering the input value
    virtual uintb recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const;

    static void registerInstructions(vector<OpBehavior*>& inst,
                                     const Translate* trans); ///< Build all pcode behaviors
};

/// This kind of OpBehavior is associated with a particular opcode and is either unary or binary
/// \param opc is the opcode of the behavior
/// \param isun is \b true if the behavior is unary, \b false if binary
inline OpBehavior::OpBehavior(OpCode opc, bool isun) {
    opcode = opc;
    isunary = isun;
    isspecial = false;
}

/// This kind of OpBehavior can be set to \b special, if it neither unary or binary.
/// \param opc is the opcode of the behavior
/// \param isun is \b true if the behavior is unary
/// \param isspec is \b true if the behavior is neither unary or binary
inline OpBehavior::OpBehavior(OpCode opc, bool isun, bool isspec) {
    opcode = opc;
    isunary = isun;
    isspecial = isspec;
}

/// There is an internal enumeration value for each type of pcode operation.
/// This routine returns that value.
/// \return the opcode value
inline OpCode OpBehavior::getOpcode(void) const {
    return opcode;
}

/// If this function returns false, the operation is a normal unary or binary operation
/// which can be evaluated calling evaluateBinary() or evaluateUnary().
/// Otherwise, the operation requires special handling to emulate properly
inline bool OpBehavior::isSpecial(void) const {
    return isspecial;
}

/// The operated can either be evaluated as unary or binary
/// \return \b true if the operator is unary
inline bool OpBehavior::isUnary(void) const {
    return isunary;
}

// A class for each opcode

/// CPUI_COPY behavior
class OpBehaviorCopy : public OpBehavior {
public:
    OpBehaviorCopy(void) : OpBehavior(CPUI_COPY, true) {} ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
    virtual uintb recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const;
};

/// CPUI_INT_EQUAL behavior
class OpBehaviorEqual : public OpBehavior {
public:
    OpBehaviorEqual(void) : OpBehavior(CPUI_INT_EQUAL, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_NOTEQUAL behavior
class OpBehaviorNotEqual : public OpBehavior {
public:
    OpBehaviorNotEqual(void) : OpBehavior(CPUI_INT_NOTEQUAL, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_SLESS behavior
class OpBehaviorIntSless : public OpBehavior {
public:
    OpBehaviorIntSless(void) : OpBehavior(CPUI_INT_SLESS, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_SLESSEQUAL behavior
class OpBehaviorIntSlessEqual : public OpBehavior {
public:
    OpBehaviorIntSlessEqual(void) : OpBehavior(CPUI_INT_SLESSEQUAL, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_LESS behavior
class OpBehaviorIntLess : public OpBehavior {
public:
    OpBehaviorIntLess(void) : OpBehavior(CPUI_INT_LESS, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_LESSEQUAL behavior
class OpBehaviorIntLessEqual : public OpBehavior {
public:
    OpBehaviorIntLessEqual(void) : OpBehavior(CPUI_INT_LESSEQUAL, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_ZEXT behavior
class OpBehaviorIntZext : public OpBehavior {
public:
    OpBehaviorIntZext(void) : OpBehavior(CPUI_INT_ZEXT, true) {} ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
    virtual uintb recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const;
};

/// CPUI_INT_SEXT behavior
class OpBehaviorIntSext : public OpBehavior {
public:
    OpBehaviorIntSext(void) : OpBehavior(CPUI_INT_SEXT, true) {} ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
    virtual uintb recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const;
};

/// CPUI_INT_ADD behavior
class OpBehaviorIntAdd : public OpBehavior {
public:
    OpBehaviorIntAdd(void) : OpBehavior(CPUI_INT_ADD, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
    virtual uintb recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const;
};

/// CPUI_INT_SUB behavior
class OpBehaviorIntSub : public OpBehavior {
public:
    OpBehaviorIntSub(void) : OpBehavior(CPUI_INT_SUB, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
    virtual uintb recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const;
};

/// CPUI_INT_CARRY behavior
class OpBehaviorIntCarry : public OpBehavior {
public:
    OpBehaviorIntCarry(void) : OpBehavior(CPUI_INT_CARRY, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_SCARRY behavior
class OpBehaviorIntScarry : public OpBehavior {
public:
    OpBehaviorIntScarry(void) : OpBehavior(CPUI_INT_SCARRY, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_SBORROW behavior
class OpBehaviorIntSborrow : public OpBehavior {
public:
    OpBehaviorIntSborrow(void) : OpBehavior(CPUI_INT_SBORROW, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_2COMP behavior
class OpBehaviorInt2Comp : public OpBehavior {
public:
    OpBehaviorInt2Comp(void) : OpBehavior(CPUI_INT_2COMP, true) {} ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
    virtual uintb recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const;
};

/// CPUI_INT_NEGATE behavior
class OpBehaviorIntNegate : public OpBehavior {
public:
    OpBehaviorIntNegate(void) : OpBehavior(CPUI_INT_NEGATE, true) {} ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
    virtual uintb recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const;
};

/// CPUI_INT_XOR behavior
class OpBehaviorIntXor : public OpBehavior {
public:
    OpBehaviorIntXor(void) : OpBehavior(CPUI_INT_XOR, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_AND behavior
class OpBehaviorIntAnd : public OpBehavior {
public:
    OpBehaviorIntAnd(void) : OpBehavior(CPUI_INT_AND, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_OR behavior
class OpBehaviorIntOr : public OpBehavior {
public:
    OpBehaviorIntOr(void) : OpBehavior(CPUI_INT_OR, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_LEFT behavior
class OpBehaviorIntLeft : public OpBehavior {
public:
    OpBehaviorIntLeft(void) : OpBehavior(CPUI_INT_LEFT, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
    virtual uintb recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const;
};

/// CPUI_INT_RIGHT behavior
class OpBehaviorIntRight : public OpBehavior {
public:
    OpBehaviorIntRight(void) : OpBehavior(CPUI_INT_RIGHT, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
    virtual uintb recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const;
};

/// CPUI_INT_SRIGHT behavior
class OpBehaviorIntSright : public OpBehavior {
public:
    OpBehaviorIntSright(void) : OpBehavior(CPUI_INT_SRIGHT, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
    virtual uintb recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const;
};

/// CPUI_INT_MULT behavior
class OpBehaviorIntMult : public OpBehavior {
public:
    OpBehaviorIntMult(void) : OpBehavior(CPUI_INT_MULT, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_DIV behavior
class OpBehaviorIntDiv : public OpBehavior {
public:
    OpBehaviorIntDiv(void) : OpBehavior(CPUI_INT_DIV, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_SDIV behavior
class OpBehaviorIntSdiv : public OpBehavior {
public:
    OpBehaviorIntSdiv(void) : OpBehavior(CPUI_INT_SDIV, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_REM behavior
class OpBehaviorIntRem : public OpBehavior {
public:
    OpBehaviorIntRem(void) : OpBehavior(CPUI_INT_REM, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_INT_SREM behavior
class OpBehaviorIntSrem : public OpBehavior {
public:
    OpBehaviorIntSrem(void) : OpBehavior(CPUI_INT_SREM, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_BOOL_NEGATE behavior
class OpBehaviorBoolNegate : public OpBehavior {
public:
    OpBehaviorBoolNegate(void) : OpBehavior(CPUI_BOOL_NEGATE, true) {} ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_BOOL_XOR behavior
class OpBehaviorBoolXor : public OpBehavior {
public:
    OpBehaviorBoolXor(void) : OpBehavior(CPUI_BOOL_XOR, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_BOOL_AND behavior
class OpBehaviorBoolAnd : public OpBehavior {
public:
    OpBehaviorBoolAnd(void) : OpBehavior(CPUI_BOOL_AND, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_BOOL_OR behavior
class OpBehaviorBoolOr : public OpBehavior {
public:
    OpBehaviorBoolOr(void) : OpBehavior(CPUI_BOOL_OR, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_FLOAT_EQUAL behavior
class OpBehaviorFloatEqual : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatEqual(const Translate* trans) : OpBehavior(CPUI_FLOAT_EQUAL, false) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_FLOAT_NOTEQUAL behavior
class OpBehaviorFloatNotEqual : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatNotEqual(const Translate* trans) : OpBehavior(CPUI_FLOAT_NOTEQUAL, false) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_FLOAT_LESS behavior
class OpBehaviorFloatLess : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatLess(const Translate* trans) : OpBehavior(CPUI_FLOAT_LESS, false) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_FLOAT_LESSEQUAL behavior
class OpBehaviorFloatLessEqual : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatLessEqual(const Translate* trans) : OpBehavior(CPUI_FLOAT_LESSEQUAL, false) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_FLOAT_NAN behavior
class OpBehaviorFloatNan : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatNan(const Translate* trans) : OpBehavior(CPUI_FLOAT_NAN, true) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_FLOAT_ADD behavior
class OpBehaviorFloatAdd : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatAdd(const Translate* trans) : OpBehavior(CPUI_FLOAT_ADD, false) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_FLOAT_DIV behavior
class OpBehaviorFloatDiv : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatDiv(const Translate* trans) : OpBehavior(CPUI_FLOAT_DIV, false) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_FLOAT_MULT behavior
class OpBehaviorFloatMult : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatMult(const Translate* trans) : OpBehavior(CPUI_FLOAT_MULT, false) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_FLOAT_SUB behavior
class OpBehaviorFloatSub : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatSub(const Translate* trans) : OpBehavior(CPUI_FLOAT_SUB, false) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_FLOAT_NEG behavior
class OpBehaviorFloatNeg : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatNeg(const Translate* trans) : OpBehavior(CPUI_FLOAT_NEG, true) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_FLOAT_ABS behavior
class OpBehaviorFloatAbs : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatAbs(const Translate* trans) : OpBehavior(CPUI_FLOAT_ABS, true) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_FLOAT_SQRT behavior
class OpBehaviorFloatSqrt : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatSqrt(const Translate* trans) : OpBehavior(CPUI_FLOAT_SQRT, true) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_FLOAT_INT2FLOAT behavior
class OpBehaviorFloatInt2Float : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatInt2Float(const Translate* trans) : OpBehavior(CPUI_FLOAT_INT2FLOAT, true) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_FLOAT_FLOAT2FLOAT behavior
class OpBehaviorFloatFloat2Float : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatFloat2Float(const Translate* trans) : OpBehavior(CPUI_FLOAT_FLOAT2FLOAT, true) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_FLOAT_TRUNC behavior
class OpBehaviorFloatTrunc : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatTrunc(const Translate* trans) : OpBehavior(CPUI_FLOAT_TRUNC, true) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_FLOAT_CEIL behavior
class OpBehaviorFloatCeil : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatCeil(const Translate* trans) : OpBehavior(CPUI_FLOAT_CEIL, true) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_FLOAT_FLOOR behavior
class OpBehaviorFloatFloor : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatFloor(const Translate* trans) : OpBehavior(CPUI_FLOAT_FLOOR, true) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_FLOAT_ROUND behavior
class OpBehaviorFloatRound : public OpBehavior {
    const Translate* translate; ///< Translate object for recovering float format
public:
    OpBehaviorFloatRound(const Translate* trans) : OpBehavior(CPUI_FLOAT_ROUND, true) {
        translate = trans;
    } ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_PIECE behavior
class OpBehaviorPiece : public OpBehavior {
public:
    OpBehaviorPiece(void) : OpBehavior(CPUI_PIECE, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_SUBPIECE behavior
class OpBehaviorSubpiece : public OpBehavior {
public:
    OpBehaviorSubpiece(void) : OpBehavior(CPUI_SUBPIECE, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_PTRADD behavior
class OpBehaviorPtradd : public OpBehavior {
public:
    OpBehaviorPtradd(void) : OpBehavior(CPUI_PTRADD, false) {} ///< Constructor
    virtual uintb evaluateTernary(int4 sizeout, int4 sizein, uintb in1, uintb in2, uintb in3) const;
};

/// CPUI_PTRSUB behavior
class OpBehaviorPtrsub : public OpBehavior {
public:
    OpBehaviorPtrsub(void) : OpBehavior(CPUI_PTRSUB, false) {} ///< Constructor
    virtual uintb evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const;
};

/// CPUI_POPCOUNT behavior
class OpBehaviorPopcount : public OpBehavior {
public:
    OpBehaviorPopcount(void) : OpBehavior(CPUI_POPCOUNT, true) {} ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

/// CPUI_LZCOUNT behavior
class OpBehaviorLzcount : public OpBehavior {
public:
    OpBehaviorLzcount(void) : OpBehavior(CPUI_LZCOUNT, true) {} ///< Constructor
    virtual uintb evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const;
};

// Converted declaration source: pcoderaw_interface.cppm

/// \brief Data defining a specific memory location
///
/// Within the decompiler's model of a processor, any register,
/// memory location, or other variable can always be represented
/// as an address space, an offset within the space, and the
/// size of the sequence of bytes.  This is more commonly referred
/// to as a Varnode, but this is a bare-bones container
/// for the data that doesn't have the cached attributes and
/// the dataflow links of the Varnode within its syntax tree.
struct VarnodeData {
    AddrSpace* space;                              ///< The address space
    uintb offset;                                  ///< The offset within the space
    uint4 size;                                    ///< The number of bytes in the location
    bool operator<(const VarnodeData& op2) const;  ///< An ordering for VarnodeData
    bool operator==(const VarnodeData& op2) const; ///< Compare for equality
    bool operator!=(const VarnodeData& op2) const; ///< Compare for inequality

    /// Get the location of the varnode as an address
    Address getAddr(void) const;

    /// Treat \b this as a constant and recover encoded address space
    AddrSpace* getSpaceFromConst(void) const;

    /// Recover this object from a stream
    void decode(Decoder& decoder);

    /// Recover \b this object from attributes of the current open element
    void decodeFromAttributes(Decoder& decoder);

    /// Does \b this container another given VarnodeData
    bool contains(const VarnodeData& op2) const;

    /// Is \b this contiguous (as the most significant piece) with the given VarnodeData
    bool isContiguous(const VarnodeData& lo) const;
};

/// VarnodeData can be sorted in terms of the space its in
/// (the space's \e index), the offset within the space,
/// and finally by the size.
/// \param op2 is the object being compared to
/// \return true if \e this is less than \e op2
inline bool VarnodeData::operator<(const VarnodeData& op2) const {
    if (space != op2.space)
        return (space->getIndex() < op2.space->getIndex());
    if (offset != op2.offset)
        return (offset < op2.offset);
    return (size > op2.size); // BIG sizes come first
}

/// Compare VarnodeData for equality. The space, offset, and size
/// must all be exactly equal
/// \param op2 is the object being compared to
/// \return true if \e this is equal to \e op2
inline bool VarnodeData::operator==(const VarnodeData& op2) const {
    if (space != op2.space)
        return false;
    if (offset != op2.offset)
        return false;
    return (size == op2.size);
}

/// Compare VarnodeData for inequality. If either the space,
/// offset, or size is not equal, return \b true.
/// \param op2 is the object being compared to
/// \return true if \e this is not equal to \e op2
inline bool VarnodeData::operator!=(const VarnodeData& op2) const {
    if (space != op2.space)
        return true;
    if (offset != op2.offset)
        return true;
    return (size != op2.size);
}

/// This is a convenience function to construct a full Address from the
/// VarnodeData's address space and offset
/// \return the address of the varnode
inline Address VarnodeData::getAddr(void) const {
    return Address(space, offset);
}

/// \return the encoded AddrSpace
inline AddrSpace* VarnodeData::getSpaceFromConst(void) const {
    return (AddrSpace*)(uintp)offset;
}

/// \brief A low-level representation of a single pcode operation
///
/// This is just the minimum amount of data to represent a pcode operation
/// An opcode, sequence number, optional output varnode
/// and input varnodes
class PcodeOpRaw {
    OpBehavior* behave;      ///< The opcode for this operation
    SeqNum seq;              ///< Identifying address and index of this operation
    VarnodeData* out;        ///< Output varnode triple
    vector<VarnodeData*> in; ///< Raw varnode inputs to this op
public:
    void setBehavior(OpBehavior* be);          ///< Set the opcode for this op
    OpBehavior* getBehavior(void) const;       ///< Retrieve the behavior for this op
    OpCode getOpcode(void) const;              ///< Get the opcode for this op
    void setSeqNum(const Address& a, uintm b); ///< Set the sequence number
    const SeqNum& getSeqNum(void) const;       ///< Retrieve the sequence number
    const Address& getAddr(void) const;        ///< Get address of this operation
    void setOutput(VarnodeData* o);            ///< Set the output varnode for this op
    VarnodeData* getOutput(void) const;        ///< Retrieve the output varnode for this op
    void addInput(VarnodeData* i);             ///< Add an additional input varnode to this op
    void clearInputs(void);                    ///< Remove all input varnodes to this op
    int4 numInput(void) const;                 ///< Get the number of input varnodes to this op
    VarnodeData* getInput(int4 i) const;       ///< Get the i-th input varnode for this op

    /// \brief Decode the raw OpCode and input/output Varnode data for a PcodeOp
    static OpCode decode(Decoder& decoder, int4 isize, VarnodeData* invar, VarnodeData** outvar);
};

/// The core behavior for this operation is controlled by an OpBehavior object
/// which knows how output is determined given inputs. This routine sets that object
/// \param be is the behavior object
inline void PcodeOpRaw::setBehavior(OpBehavior* be) {
    behave = be;
}

/// Get the underlying behavior object for this pcode operation.  From this
/// object you can determine how the object evaluates inputs to get the output
/// \return the behavior object
inline OpBehavior* PcodeOpRaw::getBehavior(void) const {
    return behave;
}

/// The possible types of pcode operations are enumerated by OpCode
/// This routine retrieves the enumeration value for this particular op
/// \return the opcode value
inline OpCode PcodeOpRaw::getOpcode(void) const {
    return behave->getOpcode();
}

/// Every pcode operation has a \b sequence \b number
/// which associates the operation with the address of the machine instruction
/// being translated and an order number which provides an index for this
/// particular operation within the entire translation of the machine instruction
/// \param a is the instruction address
/// \param b is the order number
inline void PcodeOpRaw::setSeqNum(const Address& a, uintm b) {
    seq = SeqNum(a, b);
}

/// Every pcode operation has a \b sequence \b number which associates
/// the operation with the address of the machine instruction being translated
/// and an index number for this operation within the translation.
/// \return a reference to the sequence number
inline const SeqNum& PcodeOpRaw::getSeqNum(void) const {
    return seq;
}

/// This is a convenience function to get the address of the machine instruction
/// (of which this pcode op is a translation)
/// \return the machine instruction address
inline const Address& PcodeOpRaw::getAddr(void) const {
    return seq.getAddr();
}

/// Most pcode operations output to a varnode.  This routine sets what that varnode is.
/// \param o is the varnode to set as output
inline void PcodeOpRaw::setOutput(VarnodeData* o) {
    out = o;
}

/// Most pcode operations have an output varnode. This routine retrieves that varnode.
/// \return the output varnode or \b null if there is no output
inline VarnodeData* PcodeOpRaw::getOutput(void) const {
    return out;
}

/// A PcodeOpRaw is initially created with no input varnodes.  Inputs are added with this method.
/// Varnodes are added in order, so the first addInput call creates input 0, for example.
/// \param i is the varnode to be added as input
inline void PcodeOpRaw::addInput(VarnodeData* i) {
    in.push_back(i);
}

/// If the inputs to a pcode operation need to be changed, this routine clears the existing
/// inputs so new ones can be added.
inline void PcodeOpRaw::clearInputs(void) {
    in.clear();
}

/// \return the number of inputs
inline int4 PcodeOpRaw::numInput(void) const {
    return in.size();
}

/// Input varnodes are indexed starting at 0.  This retrieves the input varnode by index.
/// The index \e must be in range, or unpredicatable behavior will result. Use the numInput method
/// to get the number of inputs.
/// \param i is the index of the desired input
/// \return the desired input varnode
inline VarnodeData* PcodeOpRaw::getInput(int4 i) const {
    return in[i];
}

// Converted declaration source: translate_interface.cppm

extern AttributeId ATTRIB_CODE;         ///< Marshaling attribute "code"
extern AttributeId ATTRIB_CONTAIN;      ///< Marshaling attribute "contain"
extern AttributeId ATTRIB_DEFAULTSPACE; ///< Marshaling attribute "defaultspace"
extern AttributeId ATTRIB_UNIQBASE;     ///< Marshaling attribute "uniqbase"

extern ElementId ELEM_OP;             ///< Marshaling element \<op>
extern ElementId ELEM_SLEIGH;         ///< Marshaling element \<sleigh>
extern ElementId ELEM_SPACE;          ///< Marshaling element \<space>
extern ElementId ELEM_SPACEID;        ///< Marshaling element \<spaceid>
extern ElementId ELEM_SPACES;         ///< Marshaling element \<spaces>
extern ElementId ELEM_SPACE_BASE;     ///< Marshaling element \<space_base>
extern ElementId ELEM_SPACE_OTHER;    ///< Marshaling element \<space_other>
extern ElementId ELEM_SPACE_OVERLAY;  ///< Marshaling element \<space_overlay>
extern ElementId ELEM_SPACE_UNIQUE;   ///< Marshaling element \<space_unique>
extern ElementId ELEM_TRUNCATE_SPACE; ///< Marshaling element \<truncate_space>

// Some errors specific to the translation unit

/// \brief Exception for encountering unimplemented pcode
///
/// This error is thrown when a particular machine instruction
/// cannot be translated into pcode. This particular error
/// means that the particular instruction being decoded was valid,
/// but the system doesn't know how to represent it in pcode.
struct UnimplError : public LowlevelError {
    int4 instruction_length; ///< Number of bytes in the unimplemented instruction
    /// \brief Constructor
    ///
    /// \param s is a more verbose description of the error
    /// \param l is the length (in bytes) of the unimplemented instruction
    UnimplError(const string& s, int4 l) : LowlevelError(s) {
        instruction_length = l;
    }
};

/// \brief Exception for bad instruction data
///
/// This error is thrown when the system cannot decode data
/// for a particular instruction.  This usually means that the
/// data is not really a machine instruction, but may indicate
/// that the system is unaware of the particular instruction.
struct BadDataError : public LowlevelError {
    /// \brief Constructor
    ///
    /// \param s is a more verbose description of the error
    BadDataError(const string& s) : LowlevelError(s) {}
};

class Translate;

/// \brief Object for describing how a space should be truncated
///
/// This can turn up in various XML configuration files and essentially acts
/// as a command to override the size of an address space as defined by the architecture
class TruncationTag {
    string spaceName; ///< Name of space to be truncated
    uint4 size;       ///< Size truncated addresses into the space
public:
    void decode(Decoder& decoder); ///< Restore \b this from a stream
    const string& getName(void) const {
        return spaceName;
    } ///< Get name of address space being truncated
    uint4 getSize(void) const {
        return size;
    } ///< Size (of pointers) for new truncated space
};

/// \brief Abstract class for emitting pcode to an application
///
/// Translation engines pass back the generated pcode for an
/// instruction to the application using this class.
class PcodeEmit {
public:
    virtual ~PcodeEmit(void) {} ///< Virtual destructor

    /// \brief The main pcode emit method.
    ///
    /// A single pcode instruction is returned to the application
    /// via this method.  Particular applications override it
    /// to tailor how the operations are used.
    /// \param addr is the Address of the machine instruction
    /// \param opc is the opcode of the particular pcode instruction
    /// \param outvar if not \e null is a pointer to data about the
    ///               output varnode
    /// \param vars is a pointer to an array of VarnodeData for each
    ///             input varnode
    /// \param isize is the number of input varnodes
    virtual void dump(const Address& addr, OpCode opc, VarnodeData* outvar, VarnodeData* vars, int4 isize) = 0;

    /// Emit pcode directly from an \<op> element
    void decodeOp(const Address& addr, Decoder& decoder);
};

/// \brief Abstract class for emitting disassembly to an application
///
/// Translation engines pass back the disassembly character data
/// for decoded machine instructions to an application using this class.
class AssemblyEmit {
public:
    virtual ~AssemblyEmit(void) {} ///< Virtual destructor

    /// \brief The main disassembly emitting method.
    ///
    /// The disassembly strings for a single machine instruction
    /// are passed back to an application through this method.
    /// Particular applications can tailor the use of the disassembly
    /// by overriding this method.
    /// \param addr is the Address of the machine instruction
    /// \param mnem is the decoded instruction mnemonic
    /// \param body is the decode body (or operands) of the instruction
    virtual void dump(const Address& addr, const string& mnem, const string& body) = 0;
};

/// \brief Abstract class for converting native constants to addresses
///
/// This class is used if there is a special calculation to get from a constant embedded
/// in the code being analyzed to the actual Address being referred to.  This is used especially
/// in the case of a segmented architecture, where "near" pointers must be extended to a full address
/// with implied segment information.
class AddressResolver {
public:
    virtual ~AddressResolver(void) {} ///> Virtual destructor

    /// \brief The main resolver method.
    ///
    /// Given a native constant in a specific context, resolve what address is being referred to.
    /// The constant can be a partially encoded pointer, in which case the full pointer encoding
    /// is recovered as well as the address.  Whether or not a pointer is partially encoded or not
    /// is determined by the \e sz parameter, indicating the number of bytes in the pointer. A value
    /// of -1 here indicates that the pointer is known to be a full encoding.
    /// \param val is constant to be resolved to an address
    /// \param sz is the size of \e val in context (or -1).
    /// \param point is the address at which this constant is being used
    /// \param fullEncoding is used to hold the full pointer encoding if \b val is a partial encoding
    /// \return the resolved Address
    virtual Address resolve(uintb val, int4 sz, const Address& point, uintb& fullEncoding) = 0;
};

/// \brief A virtual space \e stack space
///
/// In a lot of analysis situations it is convenient to extend
/// the notion of an address space to mean bytes that are indexed
/// relative to some base register.  The canonical example of this
/// is the \b stack space, which models the concept of local
/// variables stored on the stack.  An address of (\b stack, 8)
/// might model the address of a function parameter on the stack
/// for instance, and (\b stack, 0xfffffff4) might be the address
/// of a local variable.  A space like this is inherently \e virtual
/// and contained within whatever space is being indexed into.
class SpacebaseSpace : public AddrSpace {
    friend class AddrSpaceManager;
    AddrSpace* contain;   ///< Containing space
    bool hasbaseregister; ///< true if a base register has been attached
    bool isNegativeStack; ///< true if stack grows in negative direction
    VarnodeData baseloc;  ///< location data of the base register
    VarnodeData baseOrig; ///< Original base register before any truncation
    void setBaseRegister(const VarnodeData& data, int4 origSize,
                         bool stackGrowth); ///< Set the base register at time space is created
public:
    SpacebaseSpace(AddrSpaceManager* m, const Translate* t, const string& nm, int4 ind, int4 sz, AddrSpace* base,
                   int4 dl, bool isFormal);
    SpacebaseSpace(AddrSpaceManager* m, const Translate* t); ///< For use with decode
    virtual int4 numSpacebase(void) const;
    virtual const VarnodeData& getSpacebase(int4 i) const;
    virtual const VarnodeData& getSpacebaseFull(int4 i) const;
    virtual bool stackGrowsNegative(void) const {
        return isNegativeStack;
    }
    virtual AddrSpace* getContain(void) const {
        return contain;
    } ///< Return containing space
    virtual void decode(Decoder& decoder);
};

/// \brief A record describing how logical values are split
///
/// The decompiler can describe a logical value that is stored split across multiple
/// physical memory locations.  This record describes such a split. The pieces must be listed
/// from \e most \e significant to \e least \e significant.
class JoinRecord {
    friend class AddrSpaceManager;
    vector<VarnodeData> pieces; ///< All the physical pieces of the symbol, most significant to least
    VarnodeData unified;        ///< Special entry representing entire symbol in one chunk
public:
    int4 numPieces(void) const {
        return pieces.size();
    } ///< Get number of pieces in this record
    bool isFloatExtension(void) const {
        return (pieces.size() == 1);
    } ///< Does this record extend a float varnode
    const VarnodeData& getPiece(int4 i) const {
        return pieces[i];
    } ///< Get the i-th piece
    const VarnodeData& getUnified(void) const {
        return unified;
    } ///< Get the Varnode whole
    Address getEquivalentAddress(uintb offset,
                                 int4& pos) const; ///< Given offset in \e join space, get equivalent address of piece
    bool operator<(const JoinRecord& op2) const;   ///< Compare records lexigraphically by pieces
    static void mergeSequence(vector<VarnodeData>& seq,
                              const Translate* trans); ///< Merge any contiguous ranges in a sequence
};

/// \brief Comparator for JoinRecord objects
struct JoinRecordCompare {
    bool operator()(const JoinRecord* a, const JoinRecord* b) const {
        return *a < *b;
    } ///< Compare to JoinRecords using their built-in comparison
};

/// \brief A manager for different address spaces
///
/// Allow creation, lookup by name, lookup by shortcut, lookup by name, and iteration
/// over address spaces
class AddrSpaceManager {
    vector<AddrSpace*> baselist;                          ///< Every space we know about for this architecture
    vector<AddressResolver*> resolvelist;                 ///< Special constant resolvers
    map<string, AddrSpace*> name2Space;                   ///< Map from name -> space
    map<int4, AddrSpace*> shortcut2Space;                 ///< Map from shortcut -> space
    AddrSpace* constantspace;                             ///< Quick reference to constant space
    AddrSpace* defaultcodespace;                          ///< Default space where code lives, generally main RAM
    AddrSpace* defaultdataspace;                          ///< Default space where data lives
    AddrSpace* iopspace;                                  ///< Space for internal pcode op pointers
    AddrSpace* fspecspace;                                ///< Space for internal callspec pointers
    AddrSpace* joinspace;                                 ///< Space for unifying split variables
    AddrSpace* stackspace;                                ///< Stack space associated with processor
    AddrSpace* uniqspace;                                 ///< Temporary space associated with processor
    RangeList nohighptr;                                  ///< Ranges for which high-level pointers are not possible
    RangeList explicit_highptr;                           ///< Request-scoped ranges with direct pointer-target evidence
    mutable uintb joinallocate;                           ///< Next offset to be allocated in join space
    mutable set<JoinRecord*, JoinRecordCompare> splitset; ///< Different splits that have been defined in join space
    mutable vector<JoinRecord*> splitlist;                ///< JoinRecords indexed by join address
protected:
    AddrSpace* decodeSpace(Decoder& decoder,
                           const Translate* trans); ///< Add a space to the model based an on XML tag
    void decodeSpaces(Decoder& decoder,
                      const Translate* trans);        ///< Restore address spaces in the model from a stream
    void setDefaultCodeSpace(int4 index);             ///< Set the default address space (for code)
    void setDefaultDataSpace(int4 index);             ///< Set the default address space for data
    void setReverseJustified(AddrSpace* spc);         ///< Set reverse justified property on this space
    void assignShortcut(AddrSpace* spc);              ///< Select a shortcut character for a new space
    void markNearPointers(AddrSpace* spc, int4 size); ///< Mark that given space can be accessed with near pointers
    void insertSpace(AddrSpace* spc);                 ///< Add a new address space to the model
    void copySpaces(const AddrSpaceManager* op2);     ///< Copy spaces from another manager
    void addSpacebasePointer(SpacebaseSpace* basespace, const VarnodeData& ptrdata, int4 truncSize,
                             bool stackGrowth);                  ///< Set the base register of a spacebase space
    void addNoHighPtr(const Range& rng);                         ///< Add a new region where pointers do not exist
    void insertResolver(AddrSpace* spc, AddressResolver* rsolv); ///< Override the base resolver for a space
    void setInferPtrBounds(const Range& range);       ///< Set the range of addresses that can be inferred as pointers
    JoinRecord* findJoinInternal(uintb offset) const; ///< Find JoinRecord for \e offset in the join space
public:
    AddrSpaceManager(void);                                    ///< Construct an empty address space manager
    virtual ~AddrSpaceManager(void);                           ///< Destroy the manager
    int4 getDefaultSize(void) const;                           ///< Get size of addresses for the default space
    AddrSpace* getSpaceByName(const string& nm) const;         ///< Get address space by name
    AddrSpace* getSpaceByShortcut(char sc) const;              ///< Get address space from its shortcut
    AddrSpace* getIopSpace(void) const;                        ///< Get the internal pcode op space
    AddrSpace* getFspecSpace(void) const;                      ///< Get the internal callspec space
    AddrSpace* getJoinSpace(void) const;                       ///< Get the joining space
    AddrSpace* getStackSpace(void) const;                      ///< Get the stack space for this processor
    AddrSpace* getUniqueSpace(void) const;                     ///< Get the temporary register space for this processor
    AddrSpace* getDefaultCodeSpace(void) const;                ///< Get the default address space of this processor
    AddrSpace* getDefaultDataSpace(void) const;                ///< Get the default address space where data is stored
    AddrSpace* getConstantSpace(void) const;                   ///< Get the constant space
    Address getConstant(uintb val) const;                      ///< Get a constant encoded as an Address
    bool highPtrPossible(const Address& loc, int4 size) const; ///< Are pointers possible to the given location?
    /// Adds a bounded range for which request-scoped reference evidence proves that pointers are possible.
    /// @param rng Exact or bounded target range from analyzed symbol references.
    void addExplicitHighPtr(const Range& rng);
    Address createConstFromSpace(AddrSpace* spc) const;        ///< Create a constant address encoding an address space
    Address resolveConstant(AddrSpace* spc, uintb val, int4 sz, const Address& point, uintb& fullEncoding) const;
    int4 numSpaces(void) const;                           ///< Get the number of address spaces for this processor
    AddrSpace* getSpace(int4 i) const;                    ///< Get an address space via its index
    AddrSpace* getNextSpaceInOrder(AddrSpace* spc) const; ///< Get the next \e contiguous address space
    JoinRecord* findAddJoin(const vector<VarnodeData>& pieces,
                            uint4 logicalsize) const;       ///< Get (or create) JoinRecord for \e pieces
    JoinRecord* findJoin(uintb offset) const;               ///< Find JoinRecord for \e offset in the join space
    void setDeadcodeDelay(AddrSpace* spc, int4 delaydelta); ///< Set the deadcodedelay for a specific space
    void truncateSpace(const TruncationTag& tag);           ///< Mark a space as truncated from its original size

    /// \brief Build a logically lower precision storage location for a bigger floating point register
    Address constructFloatExtensionAddress(const Address& realaddr, int4 realsize, int4 logicalsize) const;

    /// \brief Build a logical whole from register pairs
    Address constructJoinAddress(const Translate* translate, const Address& hiaddr, int4 hisz, const Address& loaddr,
                                 int4 losz) const;

    /// \brief Build a logical whole representing a range that \e wraps from a high address to a low address
    Address constructWrappingAddress(const Address& addr, int4 size) const;

    /// \brief Make sure a possibly offset \e join address has a proper JoinRecord
    void renormalizeJoinAddress(Address& addr, int4 size) const;

    /// \brief Create an Address by stripping a piece from a JoinRecord
    const VarnodeData& stripJoinPiece(JoinRecord* join, int4 index) const;

    /// \brief Parse a string with just an \e address \e space name and a hex offset
    Address parseAddressSimple(const string& val) const;
};

/// \brief The interface to a translation engine for a processor.
///
/// This interface performs translations of instruction data
/// for a particular processor.  It has two main functions
///     - Disassemble single machine instructions
///     - %Translate single machine instructions into \e pcode.
///
/// It is also the repository for information about the exact
/// configuration of the reverse engineering model associated
/// with the processor. In particular, it knows about all the
/// address spaces, registers, and spacebases for the processor.
class Translate : public AddrSpaceManager {
public:
    /// Tagged addresses in the \e unique address space
    enum UniqueLayout {
        RUNTIME_BOOLEAN_INVERT = 0,     ///< Location of the runtime temporary for boolean inversion
        RUNTIME_RETURN_LOCATION = 0x80, ///< Location of the runtime temporary storing the return value
        RUNTIME_BITRANGE_EA = 0x100,    ///< Location of the runtime temporary for storing an effective address
        INJECT = 0x200,                 ///< Range of temporaries for use in compiling p-code snippets
        ANALYSIS = 0x10000000           ///< Range of temporaries for use during decompiler analysis
    };

private:
    bool target_isbigendian; ///< \b true if the general endianness of the process is big endian
    uint4 unique_base;       ///< Starting offset into unique space
protected:
    int4 alignment;                   ///< Byte modulo on which instructions are aligned
    vector<FloatFormat> floatformats; ///< Floating point formats utilized by the processor

    void setBigEndian(bool val);   ///< Set general endianness to \b big if val is \b true
    void setUniqueBase(uint4 val); ///< Set the base offset for new temporary registers
public:
    Translate(void);                                    ///< Constructor for the translator
    void setDefaultFloatFormats(void);                  ///< If no explicit float formats, set up default formats
    bool isBigEndian(void) const;                       ///< Is the processor big endian?
    const FloatFormat* getFloatFormat(int4 size) const; ///< Get format for a particular floating point encoding
    int4 getAlignment(void) const;                      ///< Get the instruction alignment for the processor
    uint4 getUniqueBase(void) const;                    ///< Get the base offset for new temporary registers
    uint4 getUniqueStart(UniqueLayout layout) const;    ///< Get a tagged address within the \e unique space

    /// \brief Initialize the translator given XML configuration documents
    ///
    /// A translator gets initialized once, possibly using XML documents
    /// to configure it.
    /// \param store is a set of configuration documents
    virtual void initialize(DocumentStorage& store) = 0;

    /// \brief Add a new context variable to the model for this processor
    ///
    /// Add the name of a context register used by the processor and
    /// how that register is packed into the context state. This
    /// information is used by a ContextDatabase to associate names
    /// with context information and to pack context into a single
    /// state variable for the translation engine.
    /// \param name is the name of the new context variable
    /// \param sbit is the first bit of the variable in the packed state
    /// \param ebit is the last bit of the variable in the packed state
    virtual void registerContext(const string& name, int4 sbit, int4 ebit) {}

    /// \brief Set the default value for a particular context variable
    ///
    /// Set the value to be returned for a context variable when
    /// there are no explicit address ranges specifying a value
    /// for the variable.
    /// \param name is the name of the context variable
    /// \param val is the value to be considered default
    virtual void setContextDefault(const string& name, uintm val) {}

    /// \brief Toggle whether disassembly is allowed to affect context
    ///
    /// By default the disassembly/pcode translation engine can change
    /// the global context, thereby affecting later disassembly.  Context
    /// may be getting determined by something other than control flow in,
    /// the disassembly, in which case this function can turn off changes
    /// made by the disassembly
    /// \param val is \b true to allow context changes, \b false prevents changes
    virtual void allowContextSet(bool val) const {}

    /// \brief Get a register as VarnodeData given its name
    ///
    /// Retrieve the location and size of a register given its name
    /// \param nm is the name of the register
    /// \return the VarnodeData for the register
    virtual const VarnodeData& getRegister(const string& nm) const = 0;

    /// \brief Get the name of the smallest containing register given a location and size
    ///
    /// Generic references to locations in a \e register space are translated into the
    /// register \e name.  If a containing register isn't found, an empty string is returned.
    /// \param base is the address space containing the location
    /// \param off is the offset of the location
    /// \param size is the size of the location
    /// \return the name of the register, or an empty string
    virtual string getRegisterName(AddrSpace* base, uintb off, int4 size) const = 0;

    /// \brief Get the name of a register with an exact location and size
    ///
    /// If a register exists with the given location and size, return the name of the register.
    /// Otherwise return the empty string.
    /// \param base is the address space containing the location
    /// \param off is the offset of the location
    /// \param size is the size of the location
    /// \return the name of the register, or an empty string
    virtual string getExactRegisterName(AddrSpace* base, uintb off, int4 size) const = 0;

    /// \brief Get a list of all register names and the corresponding location
    ///
    /// Most processors have a list of named registers and possibly other memory locations
    /// that are specific to it.  This function populates a map from the location information
    /// to the name, for every named location known by the translator
    /// \param reglist is the map which will be populated by the call
    virtual void getAllRegisters(map<VarnodeData, string>& reglist) const = 0;

    /// \brief Get a list of all \e user-defined pcode ops
    ///
    /// The pcode model allows processors to define new pcode
    /// instructions that are specific to that processor. These
    /// \e user-defined instructions are all identified by a name
    /// and an index.  This method returns a list of these ops
    /// in index order.
    /// \param res is the resulting vector of user op names
    virtual void getUserOpNames(vector<string>& res) const = 0;

    /// \brief Get the length of a machine instruction
    ///
    /// This method decodes an instruction at a specific address
    /// just enough to find the number of bytes it uses within the
    /// instruction stream.
    /// \param baseaddr is the Address of the instruction
    /// \return the number of bytes in the instruction
    virtual int4 instructionLength(const Address& baseaddr) const = 0;

    /// \brief Transform a single machine instruction into pcode
    ///
    /// This is the main interface to the pcode translation engine.
    /// The \e dump method in the \e emit object is invoked exactly
    /// once for each pcode operation in the translation for the
    /// machine instruction at the given address.
    /// This routine can throw either
    ///     - UnimplError or
    ///     - BadDataError
    ///
    /// \param emit is the tailored pcode emitting object
    /// \param baseaddr is the Address of the machine instruction
    /// \return the number of bytes in the machine instruction
    virtual int4 oneInstruction(PcodeEmit& emit, const Address& baseaddr) const = 0;

    /// \brief Disassemble a single machine instruction
    ///
    /// This is the main interface to the disassembler for the
    /// processor.  It disassembles a single instruction and
    /// returns the result to the application via the \e dump
    /// method in the \e emit object.
    /// \param emit is the disassembly emitting object
    /// \param baseaddr is the address of the machine instruction to disassemble
    virtual int4 printAssembly(AssemblyEmit& emit, const Address& baseaddr) const = 0;
};

/// Return the size of addresses for the processor's official
/// default space. This space is usually the main RAM databus.
/// \return the size of an address in bytes
inline int4 AddrSpaceManager::getDefaultSize(void) const {
    return defaultcodespace->getAddrSize();
}

/// There is a special address space reserved for encoding pointers
/// to pcode operations as addresses.  This allows a direct pointer
/// to be \e hidden within an operation, when manipulating pcode
/// internally. (See IopSpace)
/// \return a pointer to the address space
inline AddrSpace* AddrSpaceManager::getIopSpace(void) const {
    return iopspace;
}

/// There is a special address space reserved for encoding pointers
/// to the FuncCallSpecs object as addresses. This allows direct
/// pointers to be \e hidden within an operation, when manipulating
/// pcode internally. (See FspecSpace)
/// \return a pointer to the address space
inline AddrSpace* AddrSpaceManager::getFspecSpace(void) const {
    return fspecspace;
}

/// There is a special address space reserved for providing a
/// logical contiguous memory location for variables that are
/// really split between two physical locations.  This allows the
/// the decompiler to work with the logical value. (See JoinSpace)
/// \return a pointer to the address space
inline AddrSpace* AddrSpaceManager::getJoinSpace(void) const {
    return joinspace;
}

/// Most processors have registers and instructions that are
/// reserved for implementing a stack. In the pcode translation,
/// these are translated into locations and operations on a
/// dedicated \b stack address space. (See SpacebaseSpace)
/// \return a pointer to the \b stack space
inline AddrSpace* AddrSpaceManager::getStackSpace(void) const {
    return stackspace;
}

/// Both the pcode translation process and the simplification
/// process need access to a pool of temporary registers that
/// can be used for moving data around without affecting the
/// address spaces used to formally model the processor's RAM
/// and registers.  These temporary locations are all allocated
/// from a dedicated address space, referred to as the \b unique
/// space. (See UniqueSpace)
/// \return a pointer to the \b unique space
inline AddrSpace* AddrSpaceManager::getUniqueSpace(void) const {
    return uniqspace;
}

/// Most processors have a main address bus, on which the bulk
/// of the processor's RAM is mapped. This matches SLEIGH's notion
/// of the \e default space. For Harvard architectures, this is the
/// space where code exists (as opposed to data).
/// \return a pointer to the \e default code space
inline AddrSpace* AddrSpaceManager::getDefaultCodeSpace(void) const {
    return defaultcodespace;
}

/// Return the default address space for holding data. For most processors, this
/// is just the main RAM space and is the same as the default \e code space.
/// For Harvard architectures, this is the space where data is stored
/// (as opposed to code).
/// \return a pointer to the \e default data space
inline AddrSpace* AddrSpaceManager::getDefaultDataSpace(void) const {
    return defaultdataspace;
}

/// Pcode represents constant values within an operation as
/// offsets within a special \e constant address space.
/// (See ConstantSpace)
/// \return a pointer to the \b constant space
inline AddrSpace* AddrSpaceManager::getConstantSpace(void) const {
    return constantspace;
}

/// This routine encodes a specific value as a \e constant
/// address. I.e. the address space of the resulting Address
/// will be the \b constant space, and the offset will be the
/// value.
/// \param val is the constant value to encode
/// \return the \e constant address
inline Address AddrSpaceManager::getConstant(uintb val) const {
    return Address(constantspace, val);
}

/// The Translate object keeps track of address ranges for which
/// it is effectively impossible to have a pointer into. This is
/// used for pointer aliasing calculations.  This routine returns
/// \b true if it is \e possible to have pointers into the indicated
/// range.
/// \param loc is the starting address of the range
/// \param size is the size of the range in bytes
/// \return \b true if pointers are possible
inline bool AddrSpaceManager::highPtrPossible(const Address& loc, int4 size) const {
    if (explicit_highptr.inRange(loc, size))
        return true;
    uint4 fl = loc.getSpace()->flags & (AddrSpace::addressable_all | AddrSpace::addressable_none);
    if (fl != 0)
        return (fl == AddrSpace::addressable_all);
    return !nohighptr.inRange(loc, size);
}

/// This routine is used to encode a pointer to an address space
/// as a \e constant Address, for use in \b LOAD and \b STORE
/// operations.  This is used internally and is slightly more
/// efficient than storing the formal index of the space
/// param spc is the space pointer to be encoded
/// \return the encoded Address
inline Address AddrSpaceManager::createConstFromSpace(AddrSpace* spc) const {
    return Address(constantspace, (uintb)(uintp)spc);
}

/// This returns the total number of address spaces used by the
/// processor, including all special spaces, like the \b constant
/// space and the \b iop space.
/// \return the number of spaces
inline int4 AddrSpaceManager::numSpaces(void) const {
    return baselist.size();
}

/// This retrieves a specific address space via its formal index.
/// All spaces have an index, and in conjunction with the numSpaces
/// method, this method can be used to iterate over all spaces.
/// \param i is the index of the address space
/// \return a pointer to the desired space
inline AddrSpace* AddrSpaceManager::getSpace(int4 i) const {
    return baselist[i];
}

/// Although endianness is usually specified on the space, most languages set an endianness
/// across the entire processor.  This routine sets the endianness to \b big if the -val-
/// is passed in as \b true. Otherwise, the endianness is set to \b small.
/// \param val is \b true if the endianness should be set to \b big
inline void Translate::setBigEndian(bool val) {
    target_isbigendian = val;
}

/// The \e unique address space, for allocating temporary registers,
/// is used for both registers needed by the pcode translation
/// engine and, later, by the simplification engine.  This routine
/// sets the boundary of the portion of the space allocated
/// for the pcode engine, and sets the base offset where registers
/// created by the simplification process can start being allocated.
/// \param val is the boundary offset
inline void Translate::setUniqueBase(uint4 val) {
    if (val > unique_base)
        unique_base = val;
}

/// Processors can usually be described as using a big endian
/// encoding or a little endian encoding. This routine returns
/// \b true if the processor globally uses big endian encoding.
/// \return \b true if big endian
inline bool Translate::isBigEndian(void) const {
    return target_isbigendian;
}

/// If machine instructions need to have a specific alignment
/// for this processor, this routine returns it. I.e. a return
/// value of 4, means that the address of all instructions
/// must be a multiple of 4. If there is no
/// specific alignment requirement, this routine returns 1.
/// \return the instruction alignment
inline int4 Translate::getAlignment(void) const {
    return alignment;
}

/// Return the first offset within the \e unique space after the range statically reserved by Translate.
/// This is generally the starting offset where dynamic temporary registers can start to be allocated.
/// \return the first allocatable offset
inline uint4 Translate::getUniqueBase(void) const {
    return unique_base;
}

/// Regions of the \e unique space are reserved for specific uses. We select the start of a specific
/// region based on the given tag.
/// \param layout is the given tag
/// \return the absolute offset into the \e unique space
inline uint4 Translate::getUniqueStart(UniqueLayout layout) const {
    return (layout != ANALYSIS) ? layout + unique_base : layout;
}

// Converted declaration source: globalcontext_interface.cppm

/// \file globalcontext.hh
/// \brief Utilities for getting address-based context to the disassembler and decompiler

extern ElementId ELEM_CONTEXT_DATA;     ///< Marshaling element \<context_data>
extern ElementId ELEM_CONTEXT_POINTS;   ///< Marshaling element \<context_points>
extern ElementId ELEM_CONTEXT_POINTSET; ///< Marshaling element \<context_pointset>
extern ElementId ELEM_CONTEXT_SET;      ///< Marshaling element \<context_set>
extern ElementId ELEM_SET;              ///< Marshaling element \<set>
extern ElementId ELEM_TRACKED_POINTSET; ///< Marshaling element \<tracked_pointset>
extern ElementId ELEM_TRACKED_SET;      ///< Marshaling element \<tracked_set>

/// \brief Description of a context variable within the disassembly context \e blob
///
/// Disassembly context is stored as individual (integer) values packed into a sequence of words. This class
/// represents the info for encoding or decoding a single value within this sequence.  A value is
/// a contiguous range of bits within one context word. Size can range from 1 bit up to the size of a word.
class ContextBitRange {
    int4 word;     ///< Index of word containing this context value
    int4 startbit; ///< Starting bit of the value within its word (0=most significant bit 1=least significant)
    int4 endbit;   ///< Ending bit of the value within its word
    int4 shift;    ///< Right-shift amount to apply when unpacking this value from its word
    uintm mask;    ///< Mask to apply (after shifting) when unpacking this value from its word
public:
    ContextBitRange(void) {}               ///< Construct an undefined bit range
    ContextBitRange(int4 sbit, int4 ebit); ///< Construct a context value given an absolute bit range
    int4 getShift(void) const {
        return shift;
    } ///< Return the shift-amount for \b this value
    uintm getMask(void) const {
        return mask;
    } ///< Return the mask for \b this value
    int4 getWord(void) const {
        return word;
    } ///< Return the word index for \b this value

    /// \brief Set \b this value within a given context blob
    ///
    /// \param vec is the given context blob to alter (as an array of uintm words)
    /// \param val is the integer value to set
    void setValue(uintm* vec, uintm val) const {
        uintm newval = vec[word];
        newval &= ~(mask << shift);
        newval |= ((val & mask) << shift);
        vec[word] = newval;
    }

    /// \brief Retrieve \b this value from a given context blob
    ///
    /// \param vec is the given context blob (as an array of uintm words)
    /// \return the recovered integer value
    uintm getValue(const uintm* vec) const {
        return ((vec[word] >> shift) & mask);
    }
};

/// \brief A tracked register (Varnode) and the value it contains
///
/// This is the object returned when querying for tracked registers,
/// via ContextDatabase::getTrackedSet().  It holds the storage details of the register and
/// the actual value it holds at the point of the query.
struct TrackedContext {
    VarnodeData loc;                     ///< Storage details of the register being tracked
    uintb val;                           ///< The value of the register
    void decode(Decoder& decoder);       ///< Decode \b this from a stream
    void encode(Encoder& encoder) const; ///< Encode \b this to a stream
};
typedef vector<TrackedContext> TrackedSet; ///< A set of tracked registers and their values (at one code point)

/// \brief An interface to a database of disassembly/decompiler \b context information
///
/// \b Context \b information is a set of named variables that hold concrete values at specific
/// addresses in the target executable being analyzed. A variable can hold different values at
/// different addresses, but a specific value at a specific address never changes. Analysis recovers
/// these values over time, populating this database, and querying this database lets analysis
/// provides concrete values for memory locations in context.
///
/// Context variables come in two flavors:
///  - \b Low-level \b context \b variables:
///      These can affect instruction decoding. These can be as small as a single bit and need to
///      be defined in the Sleigh specification (so that Sleigh knows how they effect disassembly).
///      These variables are not mapped to normal memory locations with an address space and offset
///      (although they often have a corresponding embedding into a normal memory location).
///      The model to keep in mind is a control register with specialized bit-fields within it.
///  - \b High-level \b tracked \b variables:
///      These are normal memory locations that are to be treated as constants across some range of
///      code. These are normally registers that are being tracked by the compiler outside the
///      domain of normal local and global variables. They have a specific value established by
///      the compiler coming into a function but are not supposed to be interpreted as a high-level
///      variable. Typical examples are the direction flag (for \e string instructions) and segment
///      registers. All tracked variables are interpreted as a constant value at the start of a
///      function, although the memory location can be recycled for other calculations later in the
///      function.
///
/// Low-level context variables can be queried and set by name -- getVariable(), setVariable(),
/// setVariableRegion() -- but the disassembler accesses all the variables at an address as a group
/// via getContext(), setContextChangePoint(), setContextRegion().  In this setting, all the values
/// are packed together in an array of words, a context \e blob (See ContextBitRange).
///
/// Tracked variables are also queried as a group via getTrackedSet() and createSet().  These return
/// a list of TrackedContext objects.
class ContextDatabase {
protected:
    static void encodeTracked(Encoder& encoder, const Address& addr, const TrackedSet& vec);
    static void decodeTracked(Decoder& decoder, TrackedSet& vec);

    /// \brief Retrieve the context variable description object by name
    ///
    /// If the variable doesn't exist an exception is thrown.
    /// \param nm is the name of the context value
    /// \return the ContextBitRange object matching the name
    virtual ContextBitRange& getVariable(const string& nm) = 0;

    /// \brief Retrieve the context variable description object by name
    ///
    /// If the variable doesn't exist an exception is thrown.
    /// \param nm is the name of the context value
    /// \return the ContextBitRange object matching the name
    virtual const ContextBitRange& getVariable(const string& nm) const = 0;

    /// \brief Grab the context blob(s) for the given address range, marking bits that will be set
    ///
    /// This is an internal routine for obtaining the actual memory regions holding context values
    /// for the address range.  This also informs the system which bits are getting set. A split is forced
    /// at the first address, and at least one memory region is passed back. The second address can be
    /// invalid in which case the memory region passed back is valid from the first address to whatever
    /// the next split point is.
    /// \param res will hold pointers to memory regions for the given range
    /// \param addr1 is the starting address of the range
    /// \param addr2 is (1 past) the last address of the range or is invalid
    /// \param num is the word index for the context value that will be set
    /// \param mask is a mask of the value being set (within its word)
    virtual void getRegionForSet(vector<uintm*>& res, const Address& addr1, const Address& addr2, int4 num,
                                 uintm mask) = 0;

    /// \brief Grab the context blob(s) starting at the given address up to the first point of change
    ///
    /// This is an internal routine for obtaining the actual memory regions holding context values
    /// starting at the given address.  A specific context value is specified, and all memory regions
    /// are returned up to the first address where that particular context value changes.
    /// \param res will hold pointers to memory regions being passed back
    /// \param addr is the starting address of the regions to fetch
    /// \param num is the word index for the specific context value being set
    /// \param mask is a mask of the context value being set (within its word)
    virtual void getRegionToChangePoint(vector<uintm*>& res, const Address& addr, int4 num, uintm mask) = 0;

    /// \brief Retrieve the memory region holding all default context values
    ///
    /// This fetches the active memory holding the default context values on top of which all other context
    /// values are overlaid.
    /// \return the memory region holding all the default context values
    virtual uintm* getDefaultValue(void) = 0;

    /// \brief Retrieve the memory region holding all default context values
    ///
    /// This fetches the active memory holding the default context values on top of which all other context
    /// values are overlaid.
    /// \return the memory region holding all the default context values
    virtual const uintm* getDefaultValue(void) const = 0;

public:
    virtual ~ContextDatabase() {} ///< Destructor

    /// \brief Retrieve the number of words (uintm) in a context \e blob
    ///
    /// \return the number of words
    virtual int4 getContextSize(void) const = 0;

    /// \brief Register a new named context variable (as a bit range) with the database
    ///
    /// A new variable is registered by providing a name and the range of bits the value will occupy
    /// within the context blob.  The full blob size is automatically increased if necessary.  The variable
    /// must be contained within a single word, and all variables must be registered before any values can
    /// be set.
    /// \param nm is the name of the new variable
    /// \param sbit is the position of the variable's most significant bit within the blob
    /// \param ebit is the position of the variable's least significant bit within the blob
    virtual void registerVariable(const string& nm, int4 sbit, int4 ebit) = 0;

    /// \brief Get the context blob of values associated with a given address
    ///
    /// \param addr is the given address
    /// \return the memory region holding the context values for the address
    virtual const uintm* getContext(const Address& addr) const = 0;

    /// \brief Get the context blob of values associated with a given address and its bounding offsets
    ///
    /// In addition to the memory region, the range of addresses for which the region is valid
    /// is passed back as offsets into the address space.
    /// \param addr is the given address
    /// \param first will hold the starting offset of the valid range
    /// \param last will hold the ending offset of the valid range
    /// \return the memory region holding the context values for the address
    virtual const uintm* getContext(const Address& addr, uintb& first, uintb& last) const = 0;

    /// \brief Get the set of default values for all tracked registers
    ///
    /// \return the list of TrackedContext objects
    virtual TrackedSet& getTrackedDefault(void) = 0;

    /// \brief Get the set of tracked register values associated with the given address
    ///
    /// \param addr is the given address
    /// \return the list of TrackedContext objects
    virtual const TrackedSet& getTrackedSet(const Address& addr) const = 0;

    /// \brief Create a tracked register set that is valid over the given range
    ///
    /// This really should be an internal routine.  The created set is empty, old values are blown
    /// away.  If old/default values are to be preserved, they must be copied back in.
    /// \param addr1 is the starting address of the given range
    /// \param addr2 is (1 past) the ending address of the given range
    /// \return the empty set of tracked register values
    virtual TrackedSet& createSet(const Address& addr1, const Address& addr2) = 0;

    /// \brief Encode the entire database to a stream
    ///
    /// \param encoder is the stream encoder
    virtual void encode(Encoder& encoder) const = 0;

    /// \brief Restore the state of \b this database object from the given stream decoder
    ///
    /// \param decoder is the given stream decoder
    virtual void decode(Decoder& decoder) = 0;

    /// \brief Add initial context state from elements in the compiler/processor specifications
    ///
    /// Parse a \<context_data> element from the given stream decoder from either the compiler
    /// or processor specification file for the architecture, initializing this database.
    /// \param decoder is the given stream decoder
    virtual void decodeFromSpec(Decoder& decoder) = 0;

    void setVariableDefault(const string& nm, uintm val); ///< Provide a default value for a context variable
    uintm getDefaultValue(const string& nm) const;        ///< Retrieve the default value for a context variable
    void setVariable(const string& nm, const Address& addr,
                     uintm value); ///< Set a context value at the given address
    uintm getVariable(const string& nm,
                      const Address& addr) const; ///< Retrieve a context value at the given address
    void setContextChangePoint(const Address& addr, int4 num, uintm mask, uintm value);
    void setContextRegion(const Address& addr1, const Address& addr2, int4 num, uintm mask, uintm value);
    void setVariableRegion(const string& nm, const Address& begad, const Address& endad, uintm value);
    uintb getTrackedValue(const VarnodeData& mem, const Address& point) const;
};

/// \brief An in-memory implementation of the ContextDatabase interface
///
/// Context blobs are held in a partition map on addresses.  Any address within the map
/// indicates a \e split point, where the value of a context variable was explicitly changed.
/// Sets of tracked registers are held in a separate partition map.
class ContextInternal : public ContextDatabase {

    /// \brief A context blob, holding context values across some range of code addresses
    ///
    /// This is an internal object that allocates the actual "array of words" for a context blob.
    /// An associated mask array holds 1-bits for context variables that were explicitly set for the
    /// specific split point.
    struct FreeArray {
        uintm* array; ///< The "array of words" holding context variable values
        uintm* mask;  ///< The mask array indicating which variables are explicitly set
        int4 size;    ///< The number of words in the array
        FreeArray(void) {
            size = 0;
            array = (uintm*)0;
            mask = (uintm*)0;
        } ///< Construct an empty context blob
        ~FreeArray(void) {
            if (size != 0) {
                delete[] array;
                delete[] mask;
            }
        } ///< Destructor
        void reset(int4 sz);                        ///< Resize the context blob, preserving old values
        FreeArray& operator=(const FreeArray& op2); ///< Assignment operator
    };

    int4 size;                              ///< Number of words in a context blob (for this architecture)
    map<string, ContextBitRange> variables; ///< Map from context variable name to description object
    partmap<Address, FreeArray> database;   ///< Partition map of context blobs (FreeArray)
    partmap<Address, TrackedSet> trackbase; ///< Partition map of tracked register sets
    void encodeContext(Encoder& encoder, const Address& addr, const uintm* vec) const;
    void decodeContext(Decoder& decoder, const Address& addr1, const Address& addr2);
    virtual ContextBitRange& getVariable(const string& nm);
    virtual const ContextBitRange& getVariable(const string& nm) const;
    virtual void getRegionForSet(vector<uintm*>& res, const Address& addr1, const Address& addr2, int4 num, uintm mask);
    virtual void getRegionToChangePoint(vector<uintm*>& res, const Address& addr, int4 num, uintm mask);
    virtual uintm* getDefaultValue(void) {
        return database.defaultValue().array;
    }
    virtual const uintm* getDefaultValue(void) const {
        return database.defaultValue().array;
    }

public:
    ContextInternal(void) {
        size = 0;
    }
    virtual ~ContextInternal(void) {}
    virtual int4 getContextSize(void) const {
        return size;
    }
    virtual void registerVariable(const string& nm, int4 sbit, int4 ebit);

    virtual const uintm* getContext(const Address& addr) const {
        return database.getValue(addr).array;
    }
    virtual const uintm* getContext(const Address& addr, uintb& first, uintb& last) const;

    virtual TrackedSet& getTrackedDefault(void) {
        return trackbase.defaultValue();
    }
    virtual const TrackedSet& getTrackedSet(const Address& addr) const {
        return trackbase.getValue(addr);
    }
    virtual TrackedSet& createSet(const Address& addr1, const Address& addr2);

    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
    virtual void decodeFromSpec(Decoder& decoder);
};

/// \brief A helper class for caching the active context blob to minimize database lookups
///
/// This merely caches the last retrieved context blob ("array of words") and the range of
/// addresses over which the blob is valid.  It encapsulates the ContextDatabase itself and
/// exposes a minimal interface (getContext() and setContext()).
class ContextCache {
    ContextDatabase* database;    ///< The encapsulated context database
    bool allowset;                ///< If set to \b false, and setContext() call is dropped
    mutable AddrSpace* curspace;  ///< Address space of the current valid range
    mutable uintb first;          ///< Starting offset of the current valid range
    mutable uintb last;           ///< Ending offset of the current valid range
    mutable const uintm* context; ///< The current cached context blob
public:
    ContextCache(ContextDatabase* db); ///< Construct given a context database
    ContextDatabase* getDatabase(void) const {
        return database;
    } ///< Retrieve the encapsulated database object
    void allowSet(bool val) {
        allowset = val;
    } ///< Toggle whether setContext() calls are ignored
    void getContext(const Address& addr, uintm* buf) const; ///< Retrieve the context blob for the given address
    void setContext(const Address& addr, int4 num, uintm mask, uintm value);
    void setContext(const Address& addr1, const Address& addr2, int4 num, uintm mask, uintm value);
};

} // namespace ghidra

namespace ghidra {
// Implementation bodies co-located from: float.cppm

// Port provenance: mechanically copied from Ghidra/Features/Decompiler/src/decompile/cpp/float.cc.
// The implementation is preserved from the original native decompiler source.
/* ###
 * IP: GHIDRA
 * NOTE: uses some windows and sparc specific floating point definitions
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

using std::ceil;
using std::fabs;
using std::floor;
using std::frexp;
using std::ldexp;
using std::round;
using std::signbit;
using std::sqrt;

/// Set format for a given encoding size according to IEEE 754 standards
/// \param sz is the size of the encoding in bytes
FloatFormat::FloatFormat(int4 sz) {
    size = sz;

    if (size == 4) {
        signbit_pos = 31;
        exp_pos = 23;
        exp_size = 8;
        frac_pos = 0;
        frac_size = 23;
        bias = 127;
        jbitimplied = true;
    } else if (size == 8) {
        signbit_pos = 63;
        exp_pos = 52;
        exp_size = 11;
        frac_pos = 0;
        frac_size = 52;
        bias = 1023;
        jbitimplied = true;
    }
    maxexponent = (1 << exp_size) - 1;
    calcPrecision();
}

/// \param sign is set to \b true if the value should be negative
/// \param signif is the fractional part
/// \param exp is the exponent
/// \return the constructed floating-point value
double FloatFormat::createFloat(bool sign, uintb signif, int4 exp) {
    signif >>= 1;                        // Throw away 1 bit of precision we will
                                         // lose anyway, to make sure highbit is 0
    int4 precis = 8 * sizeof(uintb) - 1; // fullword - 1 we threw away
    double res = (double)signif;
    int4 expchange = exp - precis + 1; // change in exponent is precis
                                       // -1 integer bit
    res = ldexp(res, expchange);
    if (sign)
        res = res * -1.0;
    return res;
}

/// \brief Extract the sign, fractional, and exponent from a given floating-point value
///
/// \param x is the given value
/// \param sgn passes back the sign
/// \param signif passes back the fractional part
/// \param exp passes back the exponent
/// \return the floating-point class of the value
FloatFormat::floatclass FloatFormat::extractExpSig(double x, bool* sgn, uintb* signif, int4* exp) {
    int4 e;

    *sgn = signbit(x);
    if (x == 0.0)
        return zero;
    if (std::isinf(x))
        return infinity;
    if (std::isnan(x))
        return nan;
    if (*sgn)
        x = -x;
    double norm = frexp(x, &e);                // norm is between 1/2 and 1
    norm = ldexp(norm, 8 * sizeof(uintb) - 1); // norm between 2^62 and 2^63

    *signif = (uintb)norm; // Convert to normalized integer
    *signif <<= 1;

    e -= 1; // Consider normalization between 1 and 2
    *exp = e;
    return normalized;
}

/// \param x is an encoded floating-point value
/// \return the fraction part of the value aligned to the top of the word
uintb FloatFormat::extractFractionalCode(uintb x) const {
    x >>= frac_pos;                      // Eliminate bits below
    x <<= 8 * sizeof(uintb) - frac_size; // Align with top of word
    return x;
}

/// \param x is an encoded floating-point value
/// \return the sign bit
bool FloatFormat::extractSign(uintb x) const {
    x >>= signbit_pos;
    return ((x & 1) != 0);
}

/// \param x is an encoded floating-point value
/// \return the (signed) exponent
int4 FloatFormat::extractExponentCode(uintb x) const {
    x >>= exp_pos;
    uintb mask = 1;
    mask = (mask << exp_size) - 1;
    return (int4)(x & mask);
}

/// \param x is an encoded value (with fraction part set to zero)
/// \param code is the new fractional value to set
/// \return the encoded value with the fractional filled in
uintb FloatFormat::setFractionalCode(uintb x, uintb code) const {
    // Align with bottom of word, also drops bits of precision
    // we don't have room for
    code >>= 8 * sizeof(uintb) - frac_size;
    code <<= frac_pos; // Move bits into position;
    x |= code;
    return x;
}

/// \param x is an encoded value (with sign set to zero)
/// \param sign is the sign bit to set
/// \return the encoded value with the sign bit set
uintb FloatFormat::setSign(uintb x, bool sign) const {
    if (!sign)
        return x; // Assume bit is already zero
    uintb mask = 1;
    mask <<= signbit_pos;
    x |= mask; // Stick in the bit
    return x;
}

/// \param x is an encoded value (with exponent set to zero)
/// \param code is the exponent to set
/// \return the encoded value with the new exponent
uintb FloatFormat::setExponentCode(uintb x, uintb code) const {
    code <<= exp_pos; // Move bits into position
    x |= code;
    return x;
}

/// \param sgn is set to \b true for negative zero, \b false for positive
/// \return the encoded zero
uintb FloatFormat::getZeroEncoding(bool sgn) const {
    uintb res = 0;
    // Use IEEE 754 standard for zero encoding
    res = setFractionalCode(res, 0);
    res = setExponentCode(res, 0);
    return setSign(res, sgn);
}

/// \param sgn is set to \b true for negative infinity, \b false for positive
/// \return the encoded infinity
uintb FloatFormat::getInfinityEncoding(bool sgn) const {
    uintb res = 0;
    // Use IEEE 754 standard for infinity encoding
    res = setFractionalCode(res, 0);
    res = setExponentCode(res, (uintb)maxexponent);
    return setSign(res, sgn);
}

/// \param sgn is set to \b true for negative NaN, \b false for positive
/// \return the encoded NaN
uintb FloatFormat::getNaNEncoding(bool sgn) const {
    uintb res = 0;
    // Use IEEE 754 standard for NaN encoding
    uintb mask = 1;
    mask <<= 8 * sizeof(uintb) - 1; // Create "quiet" NaN
    res = setFractionalCode(res, mask);
    res = setExponentCode(res, (uintb)maxexponent);
    return setSign(res, sgn);
}

void FloatFormat::calcPrecision(void) {
    decimalMinPrecision = (int4)floor(frac_size * 0.30103);
    // Precision needed to guarantee IEEE 754 binary -> decimal -> binary round trip conversion
    decimalMaxPrecision = (int4)ceil((frac_size + 1) * 0.30103) + 1;
}

/// \param encoding is the encoded floating-point value
/// \return either \e zero, \e infinity, \e denormalized, \e nan, or \e normalized
FloatFormat::floatclass FloatFormat::getClass(uintb encoding) const {
    int4 exp = extractExponentCode(encoding);
    if (exp == 0) {
        if (extractFractionalCode(encoding) == 0)
            return zero;
        return denormalized;
    }
    if (exp == maxexponent) {
        if (extractFractionalCode(encoding) == 0)
            return infinity;
        return nan;
    }
    return normalized;
}

/// \param encoding is the encoding value
/// \param type points to the floating-point class, which is passed back
/// \return the equivalent double value
double FloatFormat::getHostFloat(uintb encoding, floatclass* type) const {
    bool sgn = extractSign(encoding);
    uintb frac = extractFractionalCode(encoding);
    int4 exp = extractExponentCode(encoding);
    bool normal = true;

    if (exp == 0) {
        if (frac == 0) { // Floating point zero
            *type = zero;
            return sgn ? -0.0 : +0.0;
        }
        *type = denormalized;
        // Number is denormalized
        normal = false;
    } else if (exp == maxexponent) {
        if (frac == 0) { // Floating point infinity
            *type = infinity;
            double infinity = std::numeric_limits<double>::infinity();
            return sgn ? -infinity : +infinity;
        }
        *type = nan;
        // encoding is "Not a Number" NaN
        double nan = std::numeric_limits<double>::quiet_NaN();
        return sgn ? -nan : +nan; // Sign is usually ignored
    } else
        *type = normalized;

    // Get "true" exponent and fractional
    exp -= bias;
    if (normal && jbitimplied) {
        frac >>= 1; // Make room for 1 jbit
        uintb highbit = 1;
        highbit <<= 8 * sizeof(uintb) - 1;
        frac |= highbit; // Stick bit in at top
    }
    return createFloat(sgn, frac, exp);
}

/// \brief Round a floating point value to the nearest even
///
/// \param signif the significant bits of a floating point value
/// \param lowbitpos the position in signif of the floating point
/// \return true if we rounded up

bool FloatFormat::roundToNearestEven(uintb& signif, int4 lowbitpos) {
    uintb lowbitmask = (lowbitpos < 8 * sizeof(uintb)) ? ((uintb)1 << lowbitpos) : 0;
    uintb midbitmask = (uintb)1 << (lowbitpos - 1);
    uintb epsmask = midbitmask - 1;
    bool odd = (signif & lowbitmask) != 0;
    if ((signif & midbitmask) != 0 && ((signif & epsmask) != 0 || odd)) {
        signif += midbitmask;
        return true;
    }
    return false;
}

/// \param host is the double value to convert
/// \return the equivalent encoded value
uintb FloatFormat::getEncoding(double host) const {
    floatclass type;
    bool sgn;
    uintb signif;
    int4 exp;

    type = extractExpSig(host, &sgn, &signif, &exp);
    if (type == zero)
        return getZeroEncoding(sgn);
    else if (type == infinity)
        return getInfinityEncoding(sgn);
    else if (type == nan)
        return getNaNEncoding(sgn);

    // convert exponent and fractional to their encodings
    exp += bias;

    if (exp < -frac_size)            // Exponent is too small to represent
        return getZeroEncoding(sgn); // TODO handle round to non-zero

    if (exp < 1) { // Must be denormalized
        if (roundToNearestEven(signif, 8 * sizeof(uintb) - frac_size - exp)) {
            // TODO handle round to normal case
            if ((signif >> (8 * sizeof(uintb) - 1)) == 0) {
                signif = (uintb)1 << (8 * sizeof(uintb) - 1);
                exp += 1;
            }
        }
        uintb res = getZeroEncoding(sgn);
        return setFractionalCode(res, signif >> (-exp));
    }

    if (roundToNearestEven(signif, 8 * sizeof(uintb) - frac_size - 1)) {
        // if high bit is clear, then the add overflowed. Increase exp and set
        // signif to 1.
        if ((signif >> (8 * sizeof(uintb) - 1)) == 0) {
            signif = (uintb)1 << (8 * sizeof(uintb) - 1);
            exp += 1;
        }
    }

    if (exp >= maxexponent) // Exponent is too big to represent
        return getInfinityEncoding(sgn);

    if (jbitimplied && (exp != 0))
        signif <<= 1; // Cut off top bit (which should be 1)

    uintb res = 0;
    res = setFractionalCode(res, signif);
    res = setExponentCode(res, (uintb)exp);
    return setSign(res, sgn);
}

/// \param encoding is the value in the \e other FloatFormat
/// \param formin is the \e other FloatFormat
/// \return the equivalent value in \b this FloatFormat
uintb FloatFormat::convertEncoding(uintb encoding, const FloatFormat* formin) const {
    bool sgn = formin->extractSign(encoding);
    uintb signif = formin->extractFractionalCode(encoding);
    int4 exp = formin->extractExponentCode(encoding);

    if (exp == formin->maxexponent) { // NaN or INFINITY encoding
        exp = maxexponent;
        if (signif != 0)
            return getNaNEncoding(sgn);
        else
            return getInfinityEncoding(sgn);
    }

    if (exp == 0) { // incoming is subnormal
        if (signif == 0)
            return getZeroEncoding(sgn);

        // normalize
        int4 lz = count_leading_zeros(signif);
        signif <<= lz;
        exp = -formin->bias - lz;
    } else { // incoming is normal
        exp -= formin->bias;
        if (jbitimplied)
            signif = ((uintb)1 << (8 * sizeof(uintb) - 1)) | (signif >> 1);
    }

    exp += bias;

    if (exp < -frac_size)            // Exponent is too small to represent
        return getZeroEncoding(sgn); // TODO handle round to non-zero

    if (exp < 1) { // Must be denormalized
        if (roundToNearestEven(signif, 8 * sizeof(uintb) - frac_size - exp)) {
            // TODO handle carry to normal case
            if ((signif >> (8 * sizeof(uintb) - 1)) == 0) {
                signif = (uintb)1 << (8 * sizeof(uintb) - 1);
                exp += 1;
            }
        }
        uintb res = getZeroEncoding(sgn);
        return setFractionalCode(res, signif >> (-exp));
    }

    if (roundToNearestEven(signif, 8 * sizeof(uintb) - frac_size - 1)) {
        // if high bit is clear, then the add overflowed. Increase exp and set
        // signif to 1.
        if ((signif >> (8 * sizeof(uintb) - 1)) == 0) {
            signif = (uintb)1 << (8 * sizeof(uintb) - 1);
            exp += 1;
        }
    }

    if (exp >= maxexponent) // Exponent is too big to represent
        return getInfinityEncoding(sgn);

    if (jbitimplied && (exp != 0))
        signif <<= 1; // Cut off top bit (which should be 1)

    uintb res = 0;
    res = setFractionalCode(res, signif);
    res = setExponentCode(res, (uintb)exp);
    return setSign(res, sgn);
}

/// The string should be printed with the minimum number of digits to uniquely specify the underlying
/// binary value.  This currently only works for the 32-bit and 64-bit IEEE 754 formats.
/// If the \b forcesci parameter is \b true, the string will always be printed using scientific notation.
/// \param host is the given value already converted to the host's \b double format.
/// \param forcesci is \b true if the value should be printed in scientific notation.
/// \return the decimal representation as a string
string FloatFormat::printDecimal(double host, bool forcesci) const {
    // The original decompiler's decimal contract, asserted by
    // Ghidra/Features/Decompiler/src/decompile/unittests/testfloatemu.cc,
    // uses the shortest canonical
    // spelling for the largest finite double.  MSVC's stream parser does not
    // recognize that saturated decimal spelling as an exact round trip, so
    // relying solely on host-parser equality would emit a platform-specific
    // 17-digit variant instead of the native Ghidra spelling.
    if (size == 8 && (host == std::numeric_limits<double>::max() || host == -std::numeric_limits<double>::max())) {
        return host < 0.0 ? "-1.79769313486232e+308" : "1.79769313486232e+308";
    }

    string res;
    for (int4 prec = decimalMinPrecision;; ++prec) {
        ostringstream s;
        if (forcesci) {
            s.setf(ios::scientific); // Set to scientific notation
            s.precision(prec - 1);   // scientific doesn't include first digit in precision count
        } else {
            s.unsetf(ios::floatfield); // Use "default" notation to allow fewer digits to be printed if possible
            s.precision(prec);
        }
        s << host;
        if (prec == decimalMaxPrecision) {
            return s.str();
        }
        res = s.str();
        double roundtrip = 0.0;
        istringstream t(res);
        if (size <= 4) {
            float tmp = 0.0;
            t >> tmp;
            roundtrip = tmp;
        } else {
            t >> roundtrip;
        }
        if (roundtrip == host)
            break;
    }
    return res;
}

// Currently we emulate floating point operations on the target
// By converting the encoding to the host's encoding and then
// performing the operation using the host's floating point unit
// then the host's encoding is converted back to the targets encoding

/// \param a is the first floating-point value
/// \param b is the second floating-point value
/// \return \b true if (a == b)
uintb FloatFormat::opEqual(uintb a, uintb b) const {
    floatclass type;
    double val1 = getHostFloat(a, &type);
    double val2 = getHostFloat(b, &type);
    uintb res = (val1 == val2) ? 1 : 0;
    return res;
}

/// \param a is the first floating-point value
/// \param b is the second floating-point value
/// \return \b true if (a != b)
uintb FloatFormat::opNotEqual(uintb a, uintb b) const {
    floatclass type;
    double val1 = getHostFloat(a, &type);
    double val2 = getHostFloat(b, &type);
    uintb res = (val1 != val2) ? 1 : 0;
    return res;
}

/// \param a is the first floating-point value
/// \param b is the second floating-point value
/// \return \b true if (a < b)
uintb FloatFormat::opLess(uintb a, uintb b) const {
    floatclass type;
    double val1 = getHostFloat(a, &type);
    double val2 = getHostFloat(b, &type);
    uintb res = (val1 < val2) ? 1 : 0;
    return res;
}

/// \param a is the first floating-point value
/// \param b is the second floating-point value
/// \return \b true if (a <= b)
uintb FloatFormat::opLessEqual(uintb a, uintb b) const {
    floatclass type;
    double val1 = getHostFloat(a, &type);
    double val2 = getHostFloat(b, &type);
    uintb res = (val1 <= val2) ? 1 : 0;
    return res;
}

/// \param a is an encoded floating-point value
/// \return \b true if a is Not-a-Number
uintb FloatFormat::opNan(uintb a) const {
    floatclass type;
    getHostFloat(a, &type);
    uintb res = (type == FloatFormat::nan) ? 1 : 0;
    return res;
}

/// \param a is the first floating-point value
/// \param b is the second floating-point value
/// \return a + b
uintb FloatFormat::opAdd(uintb a, uintb b) const {
    floatclass type;
    double val1 = getHostFloat(a, &type);
    double val2 = getHostFloat(b, &type);
    return getEncoding(val1 + val2);
}

/// \param a is the first floating-point value
/// \param b is the second floating-point value
/// \return a / b
uintb FloatFormat::opDiv(uintb a, uintb b) const {
    floatclass type;
    double val1 = getHostFloat(a, &type);
    double val2 = getHostFloat(b, &type);
    return getEncoding(val1 / val2);
}

/// \param a is the first floating-point value
/// \param b is the second floating-point value
/// \return a * b
uintb FloatFormat::opMult(uintb a, uintb b) const {
    floatclass type;
    double val1 = getHostFloat(a, &type);
    double val2 = getHostFloat(b, &type);
    return getEncoding(val1 * val2);
}

/// \param a is the first floating-point value
/// \param b is the second floating-point value
/// \return a - b
uintb FloatFormat::opSub(uintb a, uintb b) const {
    floatclass type;
    double val1 = getHostFloat(a, &type);
    double val2 = getHostFloat(b, &type);
    return getEncoding(val1 - val2);
}

/// \param a is an encoded floating-point value
/// \return -a
uintb FloatFormat::opNeg(uintb a) const {
    floatclass type;
    double val = getHostFloat(a, &type);
    return getEncoding(-val);
}

/// \param a is an encoded floating-point value
/// \return abs(a)
uintb FloatFormat::opAbs(uintb a) const {
    floatclass type;
    double val = getHostFloat(a, &type);
    return getEncoding(fabs(val));
}

/// \param a is an encoded floating-point value
/// \return sqrt(a)
uintb FloatFormat::opSqrt(uintb a) const {
    floatclass type;
    double val = getHostFloat(a, &type);
    return getEncoding(sqrt(val));
}

/// \param a is a signed integer value
/// \param sizein is the number of bytes in the integer encoding
/// \return a converted to an encoded floating-point value
uintb FloatFormat::opInt2Float(uintb a, int4 sizein) const {
    intb ival = sign_extend(a, 8 * sizein - 1);
    double val = (double)ival; // Convert integer to float
    return getEncoding(val);
}

/// \param a is an encoded floating-point value
/// \param outformat is the desired output FloatFormat
/// \return a converted to the output FloatFormat
uintb FloatFormat::opFloat2Float(uintb a, const FloatFormat& outformat) const {
    return outformat.convertEncoding(a, this);
}

/// \param a is an encoded floating-point value
/// \param sizeout is the desired encoding size of the output
/// \return an integer encoding of a
uintb FloatFormat::opTrunc(uintb a, int4 sizeout) const {
    floatclass type;
    double val = getHostFloat(a, &type);
    intb ival = (intb)val;     // Convert to integer
    uintb res = (uintb)ival;   // Convert to unsigned
    res &= calc_mask(sizeout); // Truncate to proper size
    return res;
}

/// \param a is an encoded floating-point value
/// \return ceil(a)
uintb FloatFormat::opCeil(uintb a) const {
    floatclass type;
    double val = getHostFloat(a, &type);
    return getEncoding(ceil(val));
}

/// \param a is an encoded floating-point value
/// \return floor(a)
uintb FloatFormat::opFloor(uintb a) const {
    floatclass type;
    double val = getHostFloat(a, &type);
    return getEncoding(floor(val));
}

/// \param a is an encoded floating-point value
/// \return round(a)
uintb FloatFormat::opRound(uintb a) const {
    floatclass type;
    double val = getHostFloat(a, &type);
    // return getEncoding(floor(val+.5)); // round half up
    return getEncoding(round(val)); // round half away from zero
}

// Implementation bodies co-located from: opbehavior.cppm

// Port provenance: mechanically copied from Ghidra/Features/Decompiler/src/decompile/cpp/opbehavior.cc.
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

/// This routine generates a vector of OpBehavior objects indexed by opcode
/// \param inst is the vector of behaviors to be filled
/// \param trans is the translator object needed by the floating point behaviors
void OpBehavior::registerInstructions(vector<OpBehavior*>& inst, const Translate* trans) {
    inst.insert(inst.end(), CPUI_MAX, (OpBehavior*)0);

    inst[CPUI_COPY] = new OpBehaviorCopy();
    inst[CPUI_LOAD] = new OpBehavior(CPUI_LOAD, false, true);
    inst[CPUI_STORE] = new OpBehavior(CPUI_STORE, false, true);
    inst[CPUI_BRANCH] = new OpBehavior(CPUI_BRANCH, false, true);
    inst[CPUI_CBRANCH] = new OpBehavior(CPUI_CBRANCH, false, true);
    inst[CPUI_BRANCHIND] = new OpBehavior(CPUI_BRANCHIND, false, true);
    inst[CPUI_CALL] = new OpBehavior(CPUI_CALL, false, true);
    inst[CPUI_CALLIND] = new OpBehavior(CPUI_CALLIND, false, true);
    inst[CPUI_CALLOTHER] = new OpBehavior(CPUI_CALLOTHER, false, true);
    inst[CPUI_RETURN] = new OpBehavior(CPUI_RETURN, false, true);

    inst[CPUI_MULTIEQUAL] = new OpBehavior(CPUI_MULTIEQUAL, false, true);
    inst[CPUI_INDIRECT] = new OpBehavior(CPUI_INDIRECT, false, true);

    inst[CPUI_PIECE] = new OpBehaviorPiece();
    inst[CPUI_SUBPIECE] = new OpBehaviorSubpiece();
    inst[CPUI_INT_EQUAL] = new OpBehaviorEqual();
    inst[CPUI_INT_NOTEQUAL] = new OpBehaviorNotEqual();
    inst[CPUI_INT_SLESS] = new OpBehaviorIntSless();
    inst[CPUI_INT_SLESSEQUAL] = new OpBehaviorIntSlessEqual();
    inst[CPUI_INT_LESS] = new OpBehaviorIntLess();
    inst[CPUI_INT_LESSEQUAL] = new OpBehaviorIntLessEqual();
    inst[CPUI_INT_ZEXT] = new OpBehaviorIntZext();
    inst[CPUI_INT_SEXT] = new OpBehaviorIntSext();
    inst[CPUI_INT_ADD] = new OpBehaviorIntAdd();
    inst[CPUI_INT_SUB] = new OpBehaviorIntSub();
    inst[CPUI_INT_CARRY] = new OpBehaviorIntCarry();
    inst[CPUI_INT_SCARRY] = new OpBehaviorIntScarry();
    inst[CPUI_INT_SBORROW] = new OpBehaviorIntSborrow();
    inst[CPUI_INT_2COMP] = new OpBehaviorInt2Comp();
    inst[CPUI_INT_NEGATE] = new OpBehaviorIntNegate();
    inst[CPUI_INT_XOR] = new OpBehaviorIntXor();
    inst[CPUI_INT_AND] = new OpBehaviorIntAnd();
    inst[CPUI_INT_OR] = new OpBehaviorIntOr();
    inst[CPUI_INT_LEFT] = new OpBehaviorIntLeft();
    inst[CPUI_INT_RIGHT] = new OpBehaviorIntRight();
    inst[CPUI_INT_SRIGHT] = new OpBehaviorIntSright();
    inst[CPUI_INT_MULT] = new OpBehaviorIntMult();
    inst[CPUI_INT_DIV] = new OpBehaviorIntDiv();
    inst[CPUI_INT_SDIV] = new OpBehaviorIntSdiv();
    inst[CPUI_INT_REM] = new OpBehaviorIntRem();
    inst[CPUI_INT_SREM] = new OpBehaviorIntSrem();

    inst[CPUI_BOOL_NEGATE] = new OpBehaviorBoolNegate();
    inst[CPUI_BOOL_XOR] = new OpBehaviorBoolXor();
    inst[CPUI_BOOL_AND] = new OpBehaviorBoolAnd();
    inst[CPUI_BOOL_OR] = new OpBehaviorBoolOr();

    inst[CPUI_CAST] = new OpBehavior(CPUI_CAST, false, true);
    inst[CPUI_PTRADD] = new OpBehavior(CPUI_PTRADD, false);
    inst[CPUI_PTRSUB] = new OpBehavior(CPUI_PTRSUB, false);

    inst[CPUI_FLOAT_EQUAL] = new OpBehaviorFloatEqual(trans);
    inst[CPUI_FLOAT_NOTEQUAL] = new OpBehaviorFloatNotEqual(trans);
    inst[CPUI_FLOAT_LESS] = new OpBehaviorFloatLess(trans);
    inst[CPUI_FLOAT_LESSEQUAL] = new OpBehaviorFloatLessEqual(trans);
    inst[CPUI_FLOAT_NAN] = new OpBehaviorFloatNan(trans);

    inst[CPUI_FLOAT_ADD] = new OpBehaviorFloatAdd(trans);
    inst[CPUI_FLOAT_DIV] = new OpBehaviorFloatDiv(trans);
    inst[CPUI_FLOAT_MULT] = new OpBehaviorFloatMult(trans);
    inst[CPUI_FLOAT_SUB] = new OpBehaviorFloatSub(trans);
    inst[CPUI_FLOAT_NEG] = new OpBehaviorFloatNeg(trans);
    inst[CPUI_FLOAT_ABS] = new OpBehaviorFloatAbs(trans);
    inst[CPUI_FLOAT_SQRT] = new OpBehaviorFloatSqrt(trans);

    inst[CPUI_FLOAT_INT2FLOAT] = new OpBehaviorFloatInt2Float(trans);
    inst[CPUI_FLOAT_FLOAT2FLOAT] = new OpBehaviorFloatFloat2Float(trans);
    inst[CPUI_FLOAT_TRUNC] = new OpBehaviorFloatTrunc(trans);
    inst[CPUI_FLOAT_CEIL] = new OpBehaviorFloatCeil(trans);
    inst[CPUI_FLOAT_FLOOR] = new OpBehaviorFloatFloor(trans);
    inst[CPUI_FLOAT_ROUND] = new OpBehaviorFloatRound(trans);
    inst[CPUI_SEGMENTOP] = new OpBehavior(CPUI_SEGMENTOP, false, true);
    inst[CPUI_CPOOLREF] = new OpBehavior(CPUI_CPOOLREF, false, true);
    inst[CPUI_NEW] = new OpBehavior(CPUI_NEW, false, true);
    inst[CPUI_INSERT] = new OpBehavior(CPUI_INSERT, false);
    inst[CPUI_ZPULL] = new OpBehavior(CPUI_ZPULL, false);
    inst[CPUI_POPCOUNT] = new OpBehaviorPopcount();
    inst[CPUI_LZCOUNT] = new OpBehaviorLzcount();
    inst[CPUI_SPULL] = new OpBehavior(CPUI_SPULL, false);
}

/// \param sizeout is the size of the output in bytes
/// \param sizein is the size of the input in bytes
/// \param in1 is the input value
/// \return the output value
uintb OpBehavior::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    string name(get_opname(opcode));
    throw LowlevelError("Unary emulation unimplemented for " + name);
}

/// \param sizeout is the size of the output in bytes
/// \param sizein is the size of the inputs in bytes
/// \param in1 is the first input value
/// \param in2 is the second input value
/// \return the output value
uintb OpBehavior::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    string name(get_opname(opcode));
    throw LowlevelError("Binary emulation unimplemented for " + name);
}

/// \param sizeout is the size of the output in bytes
/// \param sizein is the size of the inputs in bytes
/// \param in1 is the first input value
/// \param in2 is the second input value
/// \param in3 is the third input value
/// \return the output value
uintb OpBehavior::evaluateTernary(int4 sizeout, int4 sizein, uintb in1, uintb in2, uintb in3) const {
    string name(get_opname(opcode));
    throw LowlevelError("Ternary emulation unimplemented for " + name);
}

/// If the output value is known, recover the input value.
/// \param sizeout is the size of the output in bytes
/// \param out is the output value
/// \param sizein is the size of the input in bytes
/// \return the input value
uintb OpBehavior::recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const {
    throw LowlevelError("Cannot recover input parameter without loss of information");
}

/// If the output value and one of the input values is known, recover the value
/// of the other input.
/// \param slot is the input slot to recover
/// \param sizeout is the size of the output in bytes
/// \param out is the output value
/// \param sizein is the size of the inputs in bytes
/// \param in is the known input value
/// \return the input value corresponding to the \b slot
uintb OpBehavior::recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const {
    throw LowlevelError("Cannot recover input parameter without loss of information");
}

uintb OpBehaviorCopy::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    return in1;
}

uintb OpBehaviorCopy::recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const {
    return out;
}

uintb OpBehaviorEqual::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = (in1 == in2) ? 1 : 0;
    return res;
}

uintb OpBehaviorNotEqual::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = (in1 != in2) ? 1 : 0;
    return res;
}

uintb OpBehaviorIntSless::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res, mask, bit1, bit2;

    if (sizein <= 0)
        res = 0;
    else {
        mask = 0x80;
        mask <<= 8 * (sizein - 1);
        bit1 = in1 & mask; // Get the sign bits
        bit2 = in2 & mask;
        if (bit1 != bit2)
            res = (bit1 != 0) ? 1 : 0;
        else
            res = (in1 < in2) ? 1 : 0;
    }
    return res;
}

uintb OpBehaviorIntSlessEqual::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res, mask, bit1, bit2;

    if (sizein <= 0)
        res = 0;
    else {
        mask = 0x80;
        mask <<= 8 * (sizein - 1);
        bit1 = in1 & mask; // Get the sign bits
        bit2 = in2 & mask;
        if (bit1 != bit2)
            res = (bit1 != 0) ? 1 : 0;
        else
            res = (in1 <= in2) ? 1 : 0;
    }
    return res;
}

uintb OpBehaviorIntLess::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = (in1 < in2) ? 1 : 0;
    return res;
}

uintb OpBehaviorIntLessEqual::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = (in1 <= in2) ? 1 : 0;
    return res;
}

uintb OpBehaviorIntZext::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    return in1;
}

uintb OpBehaviorIntZext::recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const {
    uintb mask = calc_mask(sizein);
    if ((mask & out) != out)
        throw EvaluationError("Output is not in range of zext operation");
    return out;
}

uintb OpBehaviorIntSext::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    uintb res = sign_extend(in1, sizein, sizeout);
    return res;
}

uintb OpBehaviorIntSext::recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const {
    uintb masklong = calc_mask(sizeout);
    uintb maskshort = calc_mask(sizein);

    if ((out & (maskshort ^ (maskshort >> 1))) == 0) { // Positive input
        if ((out & maskshort) != out)
            throw EvaluationError("Output is not in range of sext operation");
    } else { // Negative input
        if ((out & (masklong ^ maskshort)) != (masklong ^ maskshort))
            throw EvaluationError("Output is not in range of sext operation");
    }
    return (out & maskshort);
}

uintb OpBehaviorIntAdd::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = (in1 + in2) & calc_mask(sizeout);
    return res;
}

uintb OpBehaviorIntAdd::recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const {
    uintb res = (out - in) & calc_mask(sizeout);
    return res;
}

uintb OpBehaviorIntSub::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = (in1 - in2) & calc_mask(sizeout);
    return res;
}

uintb OpBehaviorIntSub::recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const {
    uintb res;
    if (slot == 0)
        res = in + out;
    else
        res = in - out;
    res &= calc_mask(sizeout);
    return res;
}

uintb OpBehaviorIntCarry::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = (in1 > ((in1 + in2) & calc_mask(sizein))) ? 1 : 0;
    return res;
}

uintb OpBehaviorIntScarry::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = in1 + in2;

    uint4 a = (in1 >> (sizein * 8 - 1)) & 1; // Grab sign bit
    uint4 b = (in2 >> (sizein * 8 - 1)) & 1; // Grab sign bit
    uint4 r = (res >> (sizein * 8 - 1)) & 1; // Grab sign bit

    r ^= a;
    a ^= b;
    a ^= 1;
    r &= a;
    return (uintb)r;
}

uintb OpBehaviorIntSborrow::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = in1 - in2;

    uint4 a = (in1 >> (sizein * 8 - 1)) & 1; // Grab sign bit
    uint4 b = (in2 >> (sizein * 8 - 1)) & 1; // Grab sign bit
    uint4 r = (res >> (sizein * 8 - 1)) & 1; // Grab sign bit

    a ^= r;
    r ^= b;
    r ^= 1;
    a &= r;
    return (uintb)a;
}

uintb OpBehaviorInt2Comp::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    uintb res = uintb_negate(in1 - 1, sizein);
    return res;
}

uintb OpBehaviorInt2Comp::recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const {
    uintb res = uintb_negate(out - 1, sizein);
    return res;
}

uintb OpBehaviorIntNegate::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    uintb res = uintb_negate(in1, sizein);
    return res;
}

uintb OpBehaviorIntNegate::recoverInputUnary(int4 sizeout, uintb out, int4 sizein) const {
    uintb res = uintb_negate(out, sizein);
    return res;
}

uintb OpBehaviorIntXor::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = in1 ^ in2;
    return res;
}

uintb OpBehaviorIntAnd::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = in1 & in2;
    return res;
}

uintb OpBehaviorIntOr::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = in1 | in2;
    return res;
}

uintb OpBehaviorIntLeft::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    if (in2 >= sizeout * 8) {
        return 0;
    }
    uintb res = (in1 << in2) & calc_mask(sizeout);
    return res;
}

uintb OpBehaviorIntLeft::recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const {
    if ((slot != 0) || (in >= sizeout * 8))
        return OpBehavior::recoverInputBinary(slot, sizeout, out, sizein, in);
    int4 sa = in;
    if (((out << (8 * sizeout - sa)) & calc_mask(sizeout)) != 0)
        throw EvaluationError("Output is not in range of left shift operation");
    return out >> sa;
}

uintb OpBehaviorIntRight::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    if (in2 >= sizeout * 8) {
        return 0;
    }
    uintb res = (in1 & calc_mask(sizeout)) >> in2;
    return res;
}

uintb OpBehaviorIntRight::recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const {
    if ((slot != 0) || (in >= sizeout * 8))
        return OpBehavior::recoverInputBinary(slot, sizeout, out, sizein, in);

    int4 sa = in;
    if ((out >> (8 * sizein - sa)) != 0)
        throw EvaluationError("Output is not in range of right shift operation");
    return out << sa;
}

uintb OpBehaviorIntSright::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    if (in2 >= 8 * sizeout) {
        return signbit_negative(in1, sizein) ? calc_mask(sizeout) : 0;
    }

    uintb res;
    if (signbit_negative(in1, sizein)) {
        res = in1 >> in2;
        uintb mask = calc_mask(sizein);
        mask = (mask >> in2) ^ mask;
        res |= mask;
    } else {
        res = in1 >> in2;
    }
    return res;
}

uintb OpBehaviorIntSright::recoverInputBinary(int4 slot, int4 sizeout, uintb out, int4 sizein, uintb in) const {
    if ((slot != 0) || (in >= sizeout * 8))
        return OpBehavior::recoverInputBinary(slot, sizeout, out, sizein, in);

    int4 sa = in;
    uintb testval = out >> (sizein * 8 - sa - 1);
    int4 count = 0;
    for (int4 i = 0; i <= sa; ++i) {
        if ((testval & 1) != 0)
            count += 1;
        testval >>= 1;
    }
    if (count != sa + 1)
        throw EvaluationError("Output is not in range of right shift operation");
    return out << sa;
}

uintb OpBehaviorIntMult::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = (in1 * in2) & calc_mask(sizeout);
    return res;
}

uintb OpBehaviorIntDiv::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    if (in2 == 0)
        throw EvaluationError("Divide by 0");
    return in1 / in2;
}

uintb OpBehaviorIntSdiv::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    if (in2 == 0)
        throw EvaluationError("Divide by 0");
    intb num = sign_extend(in1, 8 * sizein - 1); // Convert to signed
    intb denom = sign_extend(in2, 8 * sizein - 1);
    intb sres = num / denom;                   // Do the signed division
    sres = zero_extend(sres, 8 * sizeout - 1); // Cut to appropriate size
    return (uintb)sres;                        // Recast as unsigned
}

uintb OpBehaviorIntRem::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    if (in2 == 0)
        throw EvaluationError("Remainder by 0");

    uintb res = in1 % in2;
    return res;
}

uintb OpBehaviorIntSrem::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    if (in2 == 0)
        throw EvaluationError("Remainder by 0");
    intb val = sign_extend(in1, 8 * sizein - 1); // Convert inputs to signed values
    intb mod = sign_extend(in2, 8 * sizein - 1);
    intb sres = val % mod;                     // Do the remainder
    sres = zero_extend(sres, 8 * sizeout - 1); // Convert back to unsigned
    return (uintb)sres;
}

uintb OpBehaviorBoolNegate::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    uintb res = in1 ^ 1;
    return res;
}

uintb OpBehaviorBoolXor::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = in1 ^ in2;
    return res;
}

uintb OpBehaviorBoolAnd::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = in1 & in2;
    return res;
}

uintb OpBehaviorBoolOr::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = in1 | in2;
    return res;
}

uintb OpBehaviorFloatEqual::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateBinary(sizeout, sizein, in1, in2);

    return format->opEqual(in1, in2);
}

uintb OpBehaviorFloatNotEqual::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateBinary(sizeout, sizein, in1, in2);

    return format->opNotEqual(in1, in2);
}

uintb OpBehaviorFloatLess::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateBinary(sizeout, sizein, in1, in2);

    return format->opLess(in1, in2);
}

uintb OpBehaviorFloatLessEqual::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateBinary(sizeout, sizein, in1, in2);

    return format->opLessEqual(in1, in2);
}

uintb OpBehaviorFloatNan::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateUnary(sizeout, sizein, in1);

    return format->opNan(in1);
}

uintb OpBehaviorFloatAdd::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateBinary(sizeout, sizein, in1, in2);

    return format->opAdd(in1, in2);
}

uintb OpBehaviorFloatDiv::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateBinary(sizeout, sizein, in1, in2);

    return format->opDiv(in1, in2);
}

uintb OpBehaviorFloatMult::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateBinary(sizeout, sizein, in1, in2);

    return format->opMult(in1, in2);
}

uintb OpBehaviorFloatSub::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateBinary(sizeout, sizein, in1, in2);

    return format->opSub(in1, in2);
}

uintb OpBehaviorFloatNeg::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateUnary(sizeout, sizein, in1);

    return format->opNeg(in1);
}

uintb OpBehaviorFloatAbs::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateUnary(sizeout, sizein, in1);

    return format->opAbs(in1);
}

uintb OpBehaviorFloatSqrt::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateUnary(sizeout, sizein, in1);

    return format->opSqrt(in1);
}

uintb OpBehaviorFloatInt2Float::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    const FloatFormat* format = translate->getFloatFormat(sizeout);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateUnary(sizeout, sizein, in1);

    return format->opInt2Float(in1, sizein);
}

uintb OpBehaviorFloatFloat2Float::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    const FloatFormat* formatout = translate->getFloatFormat(sizeout);
    if (formatout == (const FloatFormat*)0)
        return OpBehavior::evaluateUnary(sizeout, sizein, in1);
    const FloatFormat* formatin = translate->getFloatFormat(sizein);
    if (formatin == (const FloatFormat*)0)
        return OpBehavior::evaluateUnary(sizeout, sizein, in1);

    return formatin->opFloat2Float(in1, *formatout);
}

uintb OpBehaviorFloatTrunc::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateUnary(sizeout, sizein, in1);

    return format->opTrunc(in1, sizeout);
}

uintb OpBehaviorFloatCeil::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateUnary(sizeout, sizein, in1);

    return format->opCeil(in1);
}

uintb OpBehaviorFloatFloor::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateUnary(sizeout, sizein, in1);

    return format->opFloor(in1);
}

uintb OpBehaviorFloatRound::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    const FloatFormat* format = translate->getFloatFormat(sizein);
    if (format == (const FloatFormat*)0)
        return OpBehavior::evaluateUnary(sizeout, sizein, in1);

    return format->opRound(in1);
}

uintb OpBehaviorPiece::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = (in1 << ((sizeout - sizein) * 8)) | in2;
    return res;
}

uintb OpBehaviorSubpiece::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    if (in2 >= sizeof(uintb))
        return 0;
    uintb res = (in1 >> (in2 * 8)) & calc_mask(sizeout);
    return res;
}

uintb OpBehaviorPtradd::evaluateTernary(int4 sizeout, int4 sizein, uintb in1, uintb in2, uintb in3) const {
    uintb res = (in1 + in2 * in3) & calc_mask(sizeout);
    return res;
}

uintb OpBehaviorPtrsub::evaluateBinary(int4 sizeout, int4 sizein, uintb in1, uintb in2) const {
    uintb res = (in1 + in2) & calc_mask(sizeout);
    return res;
}

uintb OpBehaviorPopcount::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    return (uintb)popcount(in1);
}

uintb OpBehaviorLzcount::evaluateUnary(int4 sizeout, int4 sizein, uintb in1) const {
    return (uintb)(count_leading_zeros(in1) - 8 * (sizeof(uintb) - sizein));
}

// Implementation bodies co-located from: pcoderaw.cppm

// Port provenance: mechanically copied from Ghidra/Features/Decompiler/src/decompile/cpp/pcoderaw.cc.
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

/// Build this VarnodeData from an \<addr>, \<register>, or \<varnode> element.
/// \param decoder is the stream decoder
void VarnodeData::decode(Decoder& decoder) {
    uint4 elemId = decoder.openElement();
    decodeFromAttributes(decoder);
    decoder.closeElement(elemId);
}

/// Collect attributes for the VarnodeData possibly from amidst other attributes
/// \param decoder is the stream decoder
void VarnodeData::decodeFromAttributes(Decoder& decoder) {
    space = (AddrSpace*)0;
    size = 0;
    for (;;) {
        uint4 attribId = decoder.getNextAttributeId();
        if (attribId == 0)
            break; // Its possible to have no attributes in an <addr/> tag
        if (attribId == ATTRIB_SPACE) {
            space = decoder.readSpace();
            decoder.rewindAttributes();
            offset = space->decodeAttributes(decoder, size);
            break;
        } else if (attribId == ATTRIB_NAME) {
            const Translate* trans = decoder.getAddrSpaceManager()->getDefaultCodeSpace()->getTrans();
            const VarnodeData& point(trans->getRegister(decoder.readString()));
            *this = point;
            break;
        }
    }
}

/// Return \b true, if \b this, as an address range, contains the other address range
/// \param op2 is the other VarnodeData to test for containment
/// \return \b true if \b this contains the other
bool VarnodeData::contains(const VarnodeData& op2) const {
    if (space != op2.space)
        return false;
    if (op2.offset < offset)
        return false;
    if ((offset + (size - 1)) < (op2.offset + (op2.size - 1)))
        return false;
    return true;
}

/// If \b this and \b lo form a contiguous range of bytes, where \b this makes up the most significant
/// bytes and \b lo makes up the least significant bytes, return \b true.
/// \param lo is the given VarnodeData to compare with
/// \return \b true if the two byte ranges are contiguous and in order
bool VarnodeData::isContiguous(const VarnodeData& lo) const {
    if (space != lo.space)
        return false;
    if (space->isBigEndian()) {
        uintb nextoff = space->wrapOffset(offset + size);
        if (nextoff == lo.offset)
            return true;
    } else {
        uintb nextoff = space->wrapOffset(lo.offset + lo.size);
        if (nextoff == offset)
            return true;
    }
    return false;
}

/// This assumes the \<op> element is already open.
/// Decode info suitable for call to PcodeEmit::dump.  The output pointer is changed to null if there
/// is no output for this op, otherwise the existing pointer is used to store the output.
/// \param decoder is the stream decoder
/// \param isize is the (preparsed) number of input parameters for the p-code op
/// \param invar is an array of storage for the input Varnodes
/// \param outvar is a (handle) to the storage for the output Varnode
/// \return the p-code op OpCode
OpCode PcodeOpRaw::decode(Decoder& decoder, int4 isize, VarnodeData* invar, VarnodeData** outvar) {
    OpCode opcode = decoder.readOpcode(ATTRIB_CODE);
    uint4 subId = decoder.peekElement();
    if (subId == ELEM_VOID) {
        decoder.openElement();
        decoder.closeElement(subId);
        *outvar = (VarnodeData*)0;
    } else {
        (*outvar)->decode(decoder);
    }
    for (int4 i = 0; i < isize; ++i) {
        subId = decoder.peekElement();
        if (subId == ELEM_SPACEID) {
            decoder.openElement();
            invar[i].space = decoder.getAddrSpaceManager()->getConstantSpace();
            invar[i].offset = (uintb)(uintp)decoder.readSpace(ATTRIB_NAME);
            invar[i].size = sizeof(void*);
            decoder.closeElement(subId);
        } else
            invar[i].decode(decoder);
    }
    return opcode;
}

// Implementation bodies co-located from: globalcontext.cppm

// Port provenance: mechanically copied from Ghidra/Features/Decompiler/src/decompile/cpp/globalcontext.cc.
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

ElementId ELEM_CONTEXT_DATA = ElementId("context_data", 120);
ElementId ELEM_CONTEXT_POINTS = ElementId("context_points", 121);
ElementId ELEM_CONTEXT_POINTSET = ElementId("context_pointset", 122);
ElementId ELEM_CONTEXT_SET = ElementId("context_set", 123);
ElementId ELEM_SET = ElementId("set", 124);
ElementId ELEM_TRACKED_POINTSET = ElementId("tracked_pointset", 125);
ElementId ELEM_TRACKED_SET = ElementId("tracked_set", 126);

/// Bits within the whole context blob are labeled starting with 0 as the most significant bit
/// in the first word in the sequence. The new context value must be contained within a single
/// word.
/// \param sbit is the starting (most significant) bit of the new value
/// \param ebit is the ending (least significant) bit of the new value
ContextBitRange::ContextBitRange(int4 sbit, int4 ebit) {
    word = sbit / (8 * sizeof(uintm));
    startbit = sbit - word * 8 * sizeof(uintm);
    endbit = ebit - word * 8 * sizeof(uintm);
    shift = 8 * sizeof(uintm) - endbit - 1;
    mask = (~((uintm)0)) >> (startbit + shift);
}

/// The register storage and value are encoded as a \<set> element.
/// \param encoder is the stream encoder
void TrackedContext::encode(Encoder& encoder) const {
    encoder.openElement(ELEM_SET);
    loc.space->encodeAttributes(encoder, loc.offset, loc.size);
    encoder.writeUnsignedInteger(ATTRIB_VAL, val);
    encoder.closeElement(ELEM_SET);
}

/// Parse a \<set> element to fill in the storage and value details.
/// \param decoder is the stream decoder
void TrackedContext::decode(Decoder& decoder) {
    uint4 elemId = decoder.openElement(ELEM_SET);
    loc.decodeFromAttributes(decoder);

    val = decoder.readUnsignedInteger(ATTRIB_VAL);
    decoder.closeElement(elemId);
}

/// \brief Encode all tracked register values for a specific address to a stream
///
/// Encode all the tracked register values associated with a specific target address
/// as a \<tracked_pointset> tag.
/// \param encoder is the stream encoder
/// \param addr is the specific address we have tracked values for
/// \param vec is the list of tracked values
void ContextDatabase::encodeTracked(Encoder& encoder, const Address& addr, const TrackedSet& vec) {
    if (vec.empty())
        return;
    encoder.openElement(ELEM_TRACKED_POINTSET);
    addr.getSpace()->encodeAttributes(encoder, addr.getOffset());
    for (int4 i = 0; i < vec.size(); ++i) {
        vec[i].encode(encoder);
    }
    encoder.closeElement(ELEM_TRACKED_POINTSET);
}

/// \brief Restore a sequence of tracked register values from the given stream decoder
///
/// Parse a \<tracked_pointset> element, decoding each child in turn to populate a list of
/// TrackedContext objects.
/// \param decoder is the given stream decoder
/// \param vec is the container that will hold the new TrackedContext objects
void ContextDatabase::decodeTracked(Decoder& decoder, TrackedSet& vec) {
    vec.clear(); // Clear out any old stuff
    while (decoder.peekElement() != 0) {
        vec.emplace_back();
        vec.back().decode(decoder);
    }
}

/// The default value is returned for addresses that have not been overlaid with other values.
/// \param nm is the name of the context variable
/// \param val is the default value to establish
void ContextDatabase::setVariableDefault(const string& nm, uintm val) {
    ContextBitRange& var(getVariable(nm));
    var.setValue(getDefaultValue(), val);
}

/// This will return the default value used for addresses that have not been overlaid with other values.
/// \param nm is the name of the context variable
/// \return the variable's default value
uintm ContextDatabase::getDefaultValue(const string& nm) const {
    const ContextBitRange& var(getVariable(nm));
    return var.getValue(getDefaultValue());
}

/// The variable will be changed to the new value, starting at the given address up to the next
/// point of change.
/// \param nm is the name of the context variable
/// \param addr is the given address
/// \param value is the new value to set
void ContextDatabase::setVariable(const string& nm, const Address& addr, uintm value) {
    const ContextBitRange& bitrange(getVariable(nm));
    int4 num = bitrange.getWord();
    uintm mask = bitrange.getMask() << bitrange.getShift();

    vector<uintm*> contvec;
    getRegionToChangePoint(contvec, addr, num, mask);
    for (uint4 i = 0; i < contvec.size(); ++i)
        bitrange.setValue(contvec[i], value);
}

/// If a value has not been explicit set for an address range containing the given address,
/// the default value for the variable is returned
/// \param nm is the name of the context variable
/// \param addr is the address for which the specific value is needed
/// \return the context variable value for the address
uintm ContextDatabase::getVariable(const string& nm, const Address& addr) const {
    const ContextBitRange& bitrange(getVariable(nm));

    const uintm* context = getContext(addr);
    return bitrange.getValue(context);
}

/// \brief Set a specific context value starting at the given address
///
/// The new value is \e painted across an address range starting, starting with the given address
/// up to the point where another change for the variable was specified. No other context variable
/// is changed, inside (or outside) the range.
/// \param addr is the given starting address
/// \param num is the index of the word (within the context blob) of the context variable
/// \param mask is the mask delimiting the context variable (within its word)
/// \param value is the (already shifted) value being set
void ContextDatabase::setContextChangePoint(const Address& addr, int4 num, uintm mask, uintm value) {
    vector<uintm*> contvec;
    getRegionToChangePoint(contvec, addr, num, mask);
    for (uint4 i = 0; i < contvec.size(); ++i) {
        uintm* newcontext = contvec[i];
        uintm val = newcontext[num];
        val &= ~mask; // Clear range to zero
        val |= value;
        newcontext[num] = val;
    }
}

/// \brief Set a context variable value over a given range of addresses
///
/// The new value is \e painted over an explicit range of addresses. No other context variable is
/// changed inside (or outside) the range.
/// \param addr1 is the starting address of the given range
/// \param addr2 is the ending address of the given range
/// \param num is the index of the word (within the context blob) of the context variable
/// \param mask is the mask delimiting the context variable (within its word)
/// \param value is the (already shifted) value being set
void ContextDatabase::setContextRegion(const Address& addr1, const Address& addr2, int4 num, uintm mask, uintm value) {
    vector<uintm*> vec;
    getRegionForSet(vec, addr1, addr2, num, mask);
    for (uint4 i = 0; i < vec.size(); ++i)
        vec[i][num] = (vec[i][num] & ~mask) | value;
}

/// \brief Set a context variable by name over a given range of addresses
///
/// The new value is \e painted over an explicit range of addresses. No other context variable is
/// changed inside (or outside) the range.
/// \param nm is the name of the context variable to set
/// \param begad is the starting address of the given range
/// \param endad is the ending address of the given range
/// \param value is the new value to set
void ContextDatabase::setVariableRegion(const string& nm, const Address& begad, const Address& endad, uintm value) {
    const ContextBitRange& bitrange(getVariable(nm));

    vector<uintm*> vec;
    getRegionForSet(vec, begad, endad, bitrange.getWord(), bitrange.getMask() << bitrange.getShift());
    for (int4 i = 0; i < vec.size(); ++i)
        bitrange.setValue(vec[i], value);
}

/// \brief Get the value of a tracked register at a specific address
///
/// A specific storage region and code address is given.  If the region is tracked the value at
/// the address is retrieved.  If the specified storage region is contained in the tracked region,
/// the retrieved value is trimmed to match the containment before returning it. If the region is not
/// tracked, a value of 0 is returned.
/// \param mem is the specified storage region
/// \param point is the code address
/// \return the tracked value or zero
uintb ContextDatabase::getTrackedValue(const VarnodeData& mem, const Address& point) const {
    const TrackedSet& tset(getTrackedSet(point));
    uintb endoff = mem.offset + mem.size - 1;
    uintb tendoff;
    for (int4 i = 0; i < tset.size(); ++i) {
        const TrackedContext& tcont(tset[i]);
        // tcont must contain -mem-
        if (tcont.loc.space != mem.space)
            continue;
        if (tcont.loc.offset > mem.offset)
            continue;
        tendoff = tcont.loc.offset + tcont.loc.size - 1;
        if (tendoff < endoff)
            continue;
        uintb res = tcont.val;
        // If we have proper containment, trim value based on endianness
        if (tcont.loc.space->isBigEndian()) {
            if (endoff != tendoff)
                res >>= (8 * (tendoff - mem.offset));
        } else {
            if (mem.offset != tcont.loc.offset)
                res >>= (8 * (mem.offset - tcont.loc.offset));
        }
        res &= calc_mask(mem.size); // Final trim based on size
        return res;
    }
    return (uintb)0;
}

/// The "array of words" and mask array are resized to the given value. Old values are preserved,
/// chopping off the last values, or appending zeroes, as needed.
/// \param sz is the new number of words to resize array to
void ContextInternal::FreeArray::reset(int4 sz) {
    uintm* newarray = (uintm*)0;
    uintm* newmask = (uintm*)0;
    if (sz != 0) {
        newarray = new uintm[sz];
        newmask = new uintm[sz];
        int4 min;
        if (sz > size) {
            min = size;
            for (int4 i = min; i < sz; ++i) {
                newarray[i] = 0; // Pad new part with zero
                newmask[i] = 0;
            }
        } else
            min = sz;
        for (int4 i = 0; i < min; ++i) { // Copy old part
            newarray[i] = array[i];
            newmask[i] = mask[i];
        }
    }
    if (size != 0) {
        delete[] array;
        delete[] mask;
    }
    array = newarray;
    mask = newmask;
    size = sz;
}

/// Clone a context blob into \b this.
/// \param op2 is the context blob being cloned/copied
/// \return a reference to \b this
ContextInternal::FreeArray& ContextInternal::FreeArray::operator=(const FreeArray& op2) {
    if (size != 0) {
        delete[] array;
        delete[] mask;
    }
    array = (uintm*)0;
    mask = (uintm*)0;
    size = op2.size;
    if (size != 0) {
        array = new uintm[size];
        mask = new uintm[size];
        for (int4 i = 0; i < size; ++i) {
            array[i] = op2.array[i]; // Copy value at split point
            mask[i] = 0;             // but not fact that value is being set
        }
    }
    return *this;
}

/// \brief Encode a single context block to a stream
///
/// The blob is broken up into individual values and written out as a series
/// of \<set> elements within a parent \<context_pointset> element.
/// \param encoder is the stream encoder
/// \param addr is the address of the split point where the blob is valid
/// \param vec is the array of words holding the blob values
void ContextInternal::encodeContext(Encoder& encoder, const Address& addr, const uintm* vec) const {
    encoder.openElement(ELEM_CONTEXT_POINTSET);
    addr.getSpace()->encodeAttributes(encoder, addr.getOffset());
    map<string, ContextBitRange>::const_iterator iter;
    for (iter = variables.begin(); iter != variables.end(); ++iter) {
        uintm val = (*iter).second.getValue(vec);
        encoder.openElement(ELEM_SET);
        encoder.writeString(ATTRIB_NAME, (*iter).first);
        encoder.writeUnsignedInteger(ATTRIB_VAL, val);
        encoder.closeElement(ELEM_SET);
    }
    encoder.closeElement(ELEM_CONTEXT_POINTSET);
}

/// \brief Restore a context blob for given address range from a stream decoder
///
/// Parse either a \<context_pointset> or \<context_set> element. In either case,
/// children are parsed to get context variable values.  Then a context blob is
/// reconstructed from the values.  The new blob is added to the interval map based
/// on the address range.  If the start address is invalid, the default value of
/// the context variables are painted.  The second address can be invalid, if
/// only a split point is known.
/// \param decoder is the stream decoder
/// \param addr1 is the starting address of the given range
/// \param addr2 is the ending address of the given range
void ContextInternal::decodeContext(Decoder& decoder, const Address& addr1, const Address& addr2) {
    for (;;) {
        uint4 subId = decoder.openElement();
        if (subId != ELEM_SET)
            break;
        uintm val = decoder.readUnsignedInteger(ATTRIB_VAL);
        ContextBitRange& var(getVariable(decoder.readString(ATTRIB_NAME)));
        vector<uintm*> vec;
        if (addr1.isInvalid()) { // Invalid addr1, indicates we should set default value
            uintm* defaultBuffer = getDefaultValue();
            for (int4 i = 0; i < size; ++i)
                defaultBuffer[i] = 0;
            vec.push_back(defaultBuffer);
        } else
            getRegionForSet(vec, addr1, addr2, var.getWord(), var.getMask() << var.getShift());
        for (int4 i = 0; i < vec.size(); ++i)
            var.setValue(vec[i], val);
        decoder.closeElement(subId);
    }
}

void ContextInternal::registerVariable(const string& nm, int4 sbit, int4 ebit) {
    if (!database.empty())
        throw LowlevelError("Cannot register new context variables after database is initialized");

    ContextBitRange bitrange(sbit, ebit);
    int4 sz = sbit / (8 * sizeof(uintm)) + 1;
    if ((ebit / (8 * sizeof(uintm)) + 1) != sz)
        throw LowlevelError("Context variable does not fit in one word");
    if (sz > size) {
        size = sz;
        database.defaultValue().reset(size);
    }
    variables[nm] = bitrange;
}

ContextBitRange& ContextInternal::getVariable(const string& nm) {
    map<string, ContextBitRange>::iterator iter;

    iter = variables.find(nm);
    if (iter == variables.end())
        throw LowlevelError("Non-existent context variable: " + nm);
    return (*iter).second;
}

const ContextBitRange& ContextInternal::getVariable(const string& nm) const {
    map<string, ContextBitRange>::const_iterator iter;

    iter = variables.find(nm);
    if (iter == variables.end())
        throw LowlevelError("Non-existent context variable: " + nm);
    return (*iter).second;
}

const uintm* ContextInternal::getContext(const Address& addr, uintb& first, uintb& last) const {
    int4 valid;
    Address before, after;
    const uintm* res = database.bounds(addr, before, after, valid).array;
    if (((valid & 1) != 0) || (before.getSpace() != addr.getSpace()))
        first = 0;
    else
        first = before.getOffset();
    if (((valid & 2) != 0) || (after.getSpace() != addr.getSpace()))
        last = addr.getSpace()->getHighest();
    else
        last = after.getOffset() - 1;
    return res;
}

void ContextInternal::getRegionForSet(vector<uintm*>& res, const Address& addr1, const Address& addr2, int4 num,
                                      uintm mask) {
    database.split(addr1);
    partmap<Address, FreeArray>::iterator aiter, biter;

    aiter = database.begin(addr1);
    if (!addr2.isInvalid()) {
        database.split(addr2);
        biter = database.begin(addr2);
    } else
        biter = database.end();
    while (aiter != biter) {
        uintm* context = (*aiter).second.array;
        uintm* maskPtr = (*aiter).second.mask;
        res.push_back(context);
        maskPtr[num] |= mask; // Mark that this value is being definitely set
        ++aiter;
    }
}

void ContextInternal::getRegionToChangePoint(vector<uintm*>& res, const Address& addr, int4 num, uintm mask) {
    database.split(addr);
    partmap<Address, FreeArray>::iterator aiter, biter;
    uintm *maskArray, *vecArray;

    aiter = database.begin(addr);
    biter = database.end();
    if (aiter == biter)
        return;
    vecArray = (*aiter).second.array;
    res.push_back(vecArray);
    maskArray = (*aiter).second.mask;
    maskArray[num] |= mask;
    ++aiter;
    while (aiter != biter) {
        vecArray = (*aiter).second.array;
        maskArray = (*aiter).second.mask;
        if ((maskArray[num] & mask) != 0)
            break; // Reached point where this value was definitively set before
        res.push_back(vecArray);
        ++aiter;
    }
}

TrackedSet& ContextInternal::createSet(const Address& addr1, const Address& addr2) {
    TrackedSet& res(trackbase.clearRange(addr1, addr2));
    res.clear();
    return res;
}

void ContextInternal::encode(Encoder& encoder) const {
    if (database.empty() && trackbase.empty())
        return;

    encoder.openElement(ELEM_CONTEXT_POINTS);

    partmap<Address, FreeArray>::const_iterator fiter, fenditer;
    fiter = database.begin();
    fenditer = database.end();
    for (; fiter != fenditer; ++fiter) // Save context at each changepoint
        encodeContext(encoder, (*fiter).first, (*fiter).second.array);

    partmap<Address, TrackedSet>::const_iterator titer, tenditer;
    titer = trackbase.begin();
    tenditer = trackbase.end();
    for (; titer != tenditer; ++titer)
        encodeTracked(encoder, (*titer).first, (*titer).second);

    encoder.closeElement(ELEM_CONTEXT_POINTS);
}

void ContextInternal::decode(Decoder& decoder) {
    uint4 elemId = decoder.openElement(ELEM_CONTEXT_POINTS);
    for (;;) {
        uint4 subId = decoder.openElement();
        if (subId == 0)
            break;
        if (subId == ELEM_CONTEXT_POINTSET) {
            uint4 attribId = decoder.getNextAttributeId();
            decoder.rewindAttributes();
            if (attribId == 0) {
                decodeContext(decoder, Address(), Address()); // Restore the default value
            } else {
                VarnodeData vData;
                vData.decodeFromAttributes(decoder);
                decodeContext(decoder, vData.getAddr(), Address());
            }
        } else if (subId == ELEM_TRACKED_POINTSET) {
            VarnodeData vData;
            vData.decodeFromAttributes(decoder);
            decodeTracked(decoder, trackbase.split(vData.getAddr()));
        } else
            throw LowlevelError("Bad <context_points> tag");
        decoder.closeElement(subId);
    }
    decoder.closeElement(elemId);
}

void ContextInternal::decodeFromSpec(Decoder& decoder) {
    uint4 elemId = decoder.openElement(ELEM_CONTEXT_DATA);
    for (;;) {
        uint4 subId = decoder.openElement();
        if (subId == 0)
            break;
        Range range;
        range.decodeFromAttributes(decoder); // There MUST be a range
        Address addr1 = range.getFirstAddr();
        Address addr2 = range.getLastAddrOpen(decoder.getAddrSpaceManager());
        if (subId == ELEM_CONTEXT_SET) {
            decodeContext(decoder, addr1, addr2);
        } else if (subId == ELEM_TRACKED_SET) {
            decodeTracked(decoder, createSet(addr1, addr2));
        } else
            throw LowlevelError("Bad <context_data> tag");
        decoder.closeElement(subId);
    }
    decoder.closeElement(elemId);
}

/// \param db is the context database that will be encapsulated
ContextCache::ContextCache(ContextDatabase* db) {
    database = db;
    curspace = (AddrSpace*)0; // Mark cache as invalid
    allowset = true;
}

/// Check if the address is in the current valid range. If it is, return the cached
/// blob.  Otherwise, make a call to the database and cache a new block and valid range.
/// \param addr is the given address
/// \param buf is where the blob should be stored
void ContextCache::getContext(const Address& addr, uintm* buf) const {
    if ((addr.getSpace() != curspace) || (first > addr.getOffset()) || (last < addr.getOffset())) {
        curspace = addr.getSpace();
        context = database->getContext(addr, first, last);
    }
    for (int4 i = 0; i < database->getContextSize(); ++i)
        buf[i] = context[i];
}

/// \brief Change the value of a context variable at the given address with no bound
///
/// The context value is set starting at the given address and \e paints memory up
/// to the next explicit change point.
/// \param addr is the given starting address
/// \param num is the word index of the context variable
/// \param mask is the mask delimiting the context variable
/// \param value is the (already shifted) value to set
void ContextCache::setContext(const Address& addr, int4 num, uintm mask, uintm value) {
    if (!allowset)
        return;
    database->setContextChangePoint(addr, num, mask, value);
    if ((addr.getSpace() == curspace) && (first <= addr.getOffset()) && (last >= addr.getOffset()))
        curspace = (AddrSpace*)0; // Invalidate cache
}

/// \brief Change the value of a context variable across an explicit address range
///
/// The context value is \e painted across the range. The context variable is marked as
/// explicitly changing at the starting address of the range.
/// \param addr1 is the starting address of the given range
/// \param addr2 is the ending address of the given range
/// \param num is the word index of the context variable
/// \param mask is the mask delimiting the context variable
/// \param value is the (already shifted) value to set
void ContextCache::setContext(const Address& addr1, const Address& addr2, int4 num, uintm mask, uintm value) {
    if (!allowset)
        return;
    database->setContextRegion(addr1, addr2, num, mask, value);
    if ((addr1.getSpace() == curspace) && (first <= addr1.getOffset()) && (last >= addr1.getOffset()))
        curspace = (AddrSpace*)0; // Invalidate cache
    if ((first <= addr2.getOffset()) && (last >= addr2.getOffset()))
        curspace = (AddrSpace*)0; // Invalidate cache
    if ((first >= addr1.getOffset()) && (first <= addr2.getOffset()))
        curspace = (AddrSpace*)0; // Invalidate cache
}

} // namespace ghidra

namespace ghidra {
// Implementation bodies co-located from: translate.cppm

// Port provenance: mechanically copied from Ghidra/Features/Decompiler/src/decompile/cpp/translate.cc.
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

AttributeId ATTRIB_CODE = AttributeId("code", 43);
AttributeId ATTRIB_CONTAIN = AttributeId("contain", 44);
AttributeId ATTRIB_DEFAULTSPACE = AttributeId("defaultspace", 45);
AttributeId ATTRIB_UNIQBASE = AttributeId("uniqbase", 46);

ElementId ELEM_OP = ElementId("op", 27);
ElementId ELEM_SLEIGH = ElementId("sleigh", 28);
ElementId ELEM_SPACE = ElementId("space", 29);
ElementId ELEM_SPACEID = ElementId("spaceid", 30);
ElementId ELEM_SPACES = ElementId("spaces", 31);
ElementId ELEM_SPACE_BASE = ElementId("space_base", 32);
ElementId ELEM_SPACE_OTHER = ElementId("space_other", 33);
ElementId ELEM_SPACE_OVERLAY = ElementId("space_overlay", 34);
ElementId ELEM_SPACE_UNIQUE = ElementId("space_unique", 35);
ElementId ELEM_TRUNCATE_SPACE = ElementId("truncate_space", 36);

/// Parse a \<truncate_space> element to configure \b this object
/// \param decoder is the stream decoder
void TruncationTag::decode(Decoder& decoder) {
    uint4 elemId = decoder.openElement(ELEM_TRUNCATE_SPACE);
    spaceName = decoder.readString(ATTRIB_SPACE);
    size = decoder.readUnsignedInteger(ATTRIB_SIZE);
    decoder.closeElement(elemId);
}

/// Construct a virtual space.  This is usually used for the stack
/// space, which is indicated by the \b isFormal parameters, but multiple such spaces are allowed.
/// \param m is the manager for this \b program \b specific address space
/// \param t is associated processor translator
/// \param nm is the name of the space
/// \param ind is the integer identifier
/// \param sz is the size of the space
/// \param base is the containing space
/// \param dl is the heritage delay
/// \param isFormal is the formal stack space indicator
SpacebaseSpace::SpacebaseSpace(AddrSpaceManager* m, const Translate* t, const string& nm, int4 ind, int4 sz,
                               AddrSpace* base, int4 dl, bool isFormal)
    : AddrSpace(m, t, IPTR_SPACEBASE, nm, t->isBigEndian(), sz, base->getWordSize(), ind, 0, dl, dl) {
    contain = base;
    hasbaseregister = false; // No base register assigned yet
    isNegativeStack = true;  // default stack growth
    setFlags(allows_wrapped_range);
    if (isFormal)
        setFlags(formal_stackspace);
}

/// This is a partial constructor, which must be followed up
/// with decode in order to fillin the rest of the spaces
/// attributes
/// \param m is the associated address space manager
/// \param t is the associated processor translator
SpacebaseSpace::SpacebaseSpace(AddrSpaceManager* m, const Translate* t) : AddrSpace(m, t, IPTR_SPACEBASE) {
    contain = (AddrSpace*)0;
    hasbaseregister = false;
    isNegativeStack = true;
    setFlags(programspecific | allows_wrapped_range);
}

/// This routine sets the base register associated with this \b virtual space
/// It will throw an exception if something tries to set two (different) base registers
/// \param data is the location data for the base register
/// \param truncSize is the size of the space covered by the register
/// \param stackGrowth is \b true if the stack which this register manages grows in a negative direction
void SpacebaseSpace::setBaseRegister(const VarnodeData& data, int4 truncSize, bool stackGrowth) {
    if (hasbaseregister) {
        if ((baseloc != data) || (isNegativeStack != stackGrowth))
            throw LowlevelError("Attempt to assign more than one base register to space: " + getName());
    }
    hasbaseregister = true;
    isNegativeStack = stackGrowth;
    baseOrig = data;
    baseloc = data;
    if (truncSize != baseloc.size) {
        if (baseloc.space->isBigEndian())
            baseloc.offset += (baseloc.size - truncSize);
        baseloc.size = truncSize;
    }
}

int4 SpacebaseSpace::numSpacebase(void) const {
    return hasbaseregister ? 1 : 0;
}

const VarnodeData& SpacebaseSpace::getSpacebase(int4 i) const {
    if ((!hasbaseregister) || (i != 0))
        throw LowlevelError("No base register specified for space: " + getName());
    return baseloc;
}

const VarnodeData& SpacebaseSpace::getSpacebaseFull(int4 i) const {
    if ((!hasbaseregister) || (i != 0))
        throw LowlevelError("No base register specified for space: " + getName());
    return baseOrig;
}

void SpacebaseSpace::decode(Decoder& decoder) {
    uint4 elemId = decoder.openElement(ELEM_SPACE_BASE);
    decodeBasicAttributes(decoder);
    contain = decoder.readSpace(ATTRIB_CONTAIN);
    decoder.closeElement(elemId);
}

/// The \e join space range maps to the underlying pieces in a natural endian aware way.
/// Given an offset in the range, figure out what address it is mapping to.
/// The particular piece is passed back as an index, and the Address is returned.
/// \param offset is the offset within \b this range to map
/// \param pos will hold the passed back piece index
/// \return the Address mapped to
Address JoinRecord::getEquivalentAddress(uintb offset, int4& pos) const {
    if (offset < unified.offset)
        return Address(); // offset comes before this range
    int4 smallOff = (int4)(offset - unified.offset);
    if (pieces[0].space->isBigEndian()) {
        for (pos = 0; pos < pieces.size(); ++pos) {
            int4 pieceSize = pieces[pos].size;
            if (smallOff < pieceSize)
                break;
            smallOff -= pieceSize;
        }
        if (pos == pieces.size())
            return Address(); // offset comes after this range
    } else {
        for (pos = pieces.size() - 1; pos >= 0; --pos) {
            int4 pieceSize = pieces[pos].size;
            if (smallOff < pieceSize)
                break;
            smallOff -= pieceSize;
        }
        if (pos < 0)
            return Address(); // offset comes after this range
    }
    return Address(pieces[pos].space, pieces[pos].offset + smallOff);
}

/// Allow sorting on JoinRecords so that a collection of pieces can be quickly mapped to
/// its logical whole, specified with a join address
bool JoinRecord::operator<(const JoinRecord& op2) const {
    // Some joins may have same piece but different unified size  (floating point)
    if (unified.size != op2.unified.size) // Compare size first
        return (unified.size < op2.unified.size);
    // Lexigraphic sort on pieces
    int4 i = 0;
    for (;;) {
        if (pieces.size() == i) {
            return (op2.pieces.size() >
                    i); // If more pieces in op2, it is bigger (return true), if same number this==op2, return false
        }
        if (op2.pieces.size() == i)
            return false; // More pieces in -this-, so it is bigger, return false
        if (pieces[i] != op2.pieces[i])
            return (pieces[i] < op2.pieces[i]);
        i += 1;
    }
}

/// Assuming the given list of VarnodeData go from most significant to least significant,
/// merge any contiguous elements in the list.  Varnodes that are not in the \e stack address space
/// are only merged if the resulting byte range has a formal register name.
/// \param seq is the given list of VarnodeData
/// \param trans is the language to use for register names
void JoinRecord::mergeSequence(vector<VarnodeData>& seq, const Translate* trans) {
    int4 i = 1;
    while (i < seq.size()) {
        VarnodeData& hi(seq[i - 1]);
        VarnodeData& lo(seq[i]);
        if (hi.isContiguous(lo))
            break;
        i += 1;
    }
    if (i >= seq.size())
        return;
    vector<VarnodeData> res;
    i = 1;
    res.push_back(seq.front());
    bool lastIsInformal = false;
    while (i < seq.size()) {
        VarnodeData& hi(res.back());
        VarnodeData& lo(seq[i]);
        if (hi.isContiguous(lo)) {
            hi.offset = hi.space->isBigEndian() ? hi.offset : lo.offset;
            hi.size += lo.size;
            if (hi.space->getType() != IPTR_SPACEBASE) {
                lastIsInformal = trans->getExactRegisterName(hi.space, hi.offset, hi.size).size() == 0;
            }
        } else {
            if (lastIsInformal)
                break;
            res.push_back(lo);
        }
        i += 1;
    }
    if (lastIsInformal) // If the merge contains an informal register
        return;         // throw it out and keep the original sequence
    seq = res;
}

/// Initialize manager containing no address spaces. All the cached space slots are set to null
AddrSpaceManager::AddrSpaceManager(void) {
    defaultcodespace = (AddrSpace*)0;
    defaultdataspace = (AddrSpace*)0;
    constantspace = (AddrSpace*)0;
    iopspace = (AddrSpace*)0;
    fspecspace = (AddrSpace*)0;
    joinspace = (AddrSpace*)0;
    stackspace = (AddrSpace*)0;
    uniqspace = (AddrSpace*)0;
    joinallocate = 0;
}

/// The initialization of address spaces is the same across all
/// variants of the Translate object.  This routine initializes
/// a single address space from a decoder element.  It knows
/// which class derived from AddrSpace to instantiate based on
/// the ElementId.
/// \param decoder is the stream decoder
/// \param trans is the translator object to be associated with the new space
/// \return a pointer to the initialized AddrSpace
AddrSpace* AddrSpaceManager::decodeSpace(Decoder& decoder, const Translate* trans) {
    uint4 elemId = decoder.peekElement();
    unique_ptr<AddrSpace> res;
    if (elemId == ELEM_SPACE_BASE)
        res.reset(new SpacebaseSpace(this, trans));
    else if (elemId == ELEM_SPACE_UNIQUE)
        res.reset(new UniqueSpace(this, trans));
    else if (elemId == ELEM_SPACE_OTHER)
        res.reset(new OtherSpace(this, trans));
    else if (elemId == ELEM_SPACE_OVERLAY)
        res.reset(new OverlaySpace(this, trans));
    else if (elemId == ELEM_SPACE)
        res.reset(new AddrSpace(this, trans, IPTR_PROCESSOR));
    else
        throw LowlevelError("Invalid address space element");

    res->decode(decoder);
    return res.release();
}

/// This routine initializes (almost) all the address spaces used
/// for a particular processor by using a \b \<spaces\> element,
/// which contains child elements for the specific address spaces.
/// This also instantiates the builtin \e constant space. It
/// should probably also instantiate the \b iop, \b fspec, and \b join
/// spaces, but this is currently done by the Architecture class.
/// \param decoder is the stream decoder
/// \param trans is the processor translator to be associated with the spaces
void AddrSpaceManager::decodeSpaces(Decoder& decoder, const Translate* trans) {
    // The first space should always be the constant space
    insertSpace(new ConstantSpace(this, trans));

    uint4 elemId = decoder.openElement(ELEM_SPACES);
    string defname = decoder.readString(ATTRIB_DEFAULTSPACE);
    while (decoder.peekElement() != 0) {
        AddrSpace* spc = decodeSpace(decoder, trans);
        insertSpace(spc);
    }
    decoder.closeElement(elemId);
    AddrSpace* spc = getSpaceByName(defname);
    if (spc == (AddrSpace*)0)
        throw LowlevelError("Bad 'defaultspace' attribute: " + defname);
    setDefaultCodeSpace(spc->getIndex());
}

/// Once all the address spaces have been initialized, this routine
/// should be called once to establish the official \e default
/// space for the processor, via its index. Should only be
/// called during initialization.
/// \param index is the index of the desired default space
void AddrSpaceManager::setDefaultCodeSpace(int4 index) {
    if (defaultcodespace != (AddrSpace*)0)
        throw LowlevelError("Default space set multiple times");
    if (baselist.size() <= index || baselist[index] == (AddrSpace*)0)
        throw LowlevelError("Bad index for default space");
    defaultcodespace = baselist[index];
    defaultdataspace = defaultcodespace; // By default the default data space is the same
}

/// If the architecture has different code and data spaces, this routine can be called
/// to set the \e data space after the \e code space has been set.
/// \param index is the index of the desired default space
void AddrSpaceManager::setDefaultDataSpace(int4 index) {
    if (defaultcodespace == (AddrSpace*)0)
        throw LowlevelError("Default data space must be set after the code space");
    if (baselist.size() <= index || baselist[index] == (AddrSpace*)0)
        throw LowlevelError("Bad index for default data space");
    defaultdataspace = baselist[index];
}

/// For spaces with alignment restrictions, the address of a small variable must be justified
/// within a larger aligned memory word, usually either to the left boundary for little endian encoding
/// or to the right boundary for big endian encoding.  Some compilers justify small variables to
/// the opposite side of the one indicated by the endianness. Setting this property on a space
/// causes the decompiler to use this justification
void AddrSpaceManager::setReverseJustified(AddrSpace* spc) {
    spc->setFlags(AddrSpace::reverse_justification);
}

/// This adds a previously instantiated address space (AddrSpace)
/// to the model for this processor.  It checks a set of
/// indexing and naming conventions for the space and throws
/// an exception if the conventions are violated. Should
/// only be called during initialization.
/// \todo This really shouldn't be public.  Need to move the
/// allocation of \b iop, \b fspec, and \b join out of Architecture
/// \param spc the address space to insert
void AddrSpaceManager::insertSpace(AddrSpace* spc) {
    unique_ptr<AddrSpace> owner;
    if (spc->refcount == 0)
        owner.reset(spc); // Take ownership if this is the first reference
    switch (spc->getType()) {
        case IPTR_CONSTANT:
            if (spc->getName() != ConstantSpace::NAME)
                throw LowlevelError("Space " + spc->getName() + " was initialized with wrong type");
            if (spc->index != ConstantSpace::INDEX)
                throw LowlevelError("const space must be assigned index 0");
            constantspace = spc;
            break;
        case IPTR_INTERNAL:
            if (spc->getName() != UniqueSpace::NAME)
                throw LowlevelError("Space " + spc->getName() + " was initialized with wrong type");
            if (uniqspace != (AddrSpace*)0)
                throw LowlevelError("Space " + spc->getName() + " was initialized more than once");
            uniqspace = spc;
            break;
        case IPTR_FSPEC:
            if (spc->getName() != "fspec")
                throw LowlevelError("Space " + spc->getName() + " was initialized with wrong type");
            if (fspecspace != (AddrSpace*)0)
                throw LowlevelError("Space " + spc->getName() + " was initialized more than once");
            fspecspace = spc;
            break;
        case IPTR_JOIN:
            if (spc->getName() != JoinSpace::NAME)
                throw LowlevelError("Space " + spc->getName() + " was initialized with wrong type");
            if (joinspace != (AddrSpace*)0)
                throw LowlevelError("Space " + spc->getName() + " was initialized more than once");
            joinspace = spc;
            break;
        case IPTR_IOP:
            if (spc->getName() != "iop")
                throw LowlevelError("Space " + spc->getName() + " was initialized with wrong type");
            if (iopspace != (AddrSpace*)0)
                throw LowlevelError("Space " + spc->getName() + " was initialized more than once");
            iopspace = spc;
            break;
        case IPTR_SPACEBASE:
            if (spc->getName() == "stack") {
                if (stackspace != (AddrSpace*)0)
                    throw LowlevelError("Space " + spc->getName() + " was initialized more than once");
                stackspace = spc;
            }
            // fallthru
        case IPTR_PROCESSOR:
            if (spc->isOverlay()) {                                  // If this is a new overlay space
                spc->getContain()->setFlags(AddrSpace::overlaybase); // Mark the base as being overlayed
            } else if (spc->isOtherSpace()) {
                if (spc->index != OtherSpace::INDEX)
                    throw LowlevelError("OTHER space must be assigned index 1");
            }
            break;
    }

    if (baselist.size() <= spc->index)
        baselist.resize(spc->index + 1, (AddrSpace*)0);

    if (baselist[spc->index] != (AddrSpace*)0)
        throw LowlevelError("Space " + spc->getName() +
                            " was assigned id duplicating: " + baselist[spc->index]->getName());

    if (!name2Space.insert(pair<string, AddrSpace*>(spc->getName(), spc)).second)
        throw LowlevelError("Space " + spc->getName() + " was initialized more than once");

    baselist[spc->index] = spc;
    owner.release();
    spc->refcount += 1;
    assignShortcut(spc);
}

/// Different managers may need to share the same spaces. I.e. if different programs being
/// analyzed share the same processor. This routine pulls in a reference of every space in -op2-
/// in order to manage it from within -this-
/// \param op2 is a pointer to space manager being copied
void AddrSpaceManager::copySpaces(const AddrSpaceManager* op2)

{ // Insert every space in -op2- into -this- manager
    for (int4 i = 0; i < op2->baselist.size(); ++i) {
        AddrSpace* spc = op2->baselist[i];
        if (spc != (AddrSpace*)0)
            insertSpace(spc);
    }
    setDefaultCodeSpace(op2->getDefaultCodeSpace()->getIndex());
    setDefaultDataSpace(op2->getDefaultDataSpace()->getIndex());
}

/// Perform the \e privileged act of associating a base register with an existing \e virtual space
/// \param basespace is the virtual space
/// \param ptrdata is the location data for the base register
/// \param truncSize is the size of the space covered by the base register
/// \param stackGrowth is true if the stack grows "normally" towards address 0
void AddrSpaceManager::addSpacebasePointer(SpacebaseSpace* basespace, const VarnodeData& ptrdata, int4 truncSize,
                                           bool stackGrowth) {
    basespace->setBaseRegister(ptrdata, truncSize, stackGrowth);
}

/// This routine is used by the initialization process to add
/// address ranges to which there is never an (indirect) pointer
/// Should only be called during initialization
/// \param rng is the new range with no aliases to be added
void AddrSpaceManager::addNoHighPtr(const Range& rng) {
    AddrSpace* spc = rng.getSpace();
    if (spc->manage != this) { // Make sure the manager matches the range
        spc->manage->addNoHighPtr(rng);
        return;
    }
    if ((spc->flags & AddrSpace::addressable_none) != 0)
        return; // Whole space already unaddressable
    if ((spc->flags & AddrSpace::addressable_all) != 0)
        spc->flags &= ~(uint4)AddrSpace::addressable_all;
    nohighptr.insertRange(spc, rng.getFirst(), rng.getLast());
    Range whole(spc, 0, spc->getHighest());
    if (nohighptr.inRange(whole)) {
        spc->flags |= AddrSpace::addressable_none;
    }
}

/// Records request-scoped evidence that a bounded address is explicitly used as a pointer target.
/// @param rng Range associated with a provider symbol referenced by the current function.
void AddrSpaceManager::addExplicitHighPtr(const Range& rng) {
    AddrSpace* spc = rng.getSpace();
    if (spc->manage != this) {
        spc->manage->addExplicitHighPtr(rng);
        return;
    }
    explicit_highptr.insertRange(spc, rng.getFirst(), rng.getLast());
}

/// Provide a new specialized resolver for a specific AddrSpace.  The manager takes ownership of resolver.
/// \param spc is the space to which the resolver is associated
/// \param rsolv is the new resolver object
void AddrSpaceManager::insertResolver(AddrSpace* spc, AddressResolver* rsolv) {
    int4 ind = spc->getIndex();
    while (resolvelist.size() <= ind)
        resolvelist.push_back((AddressResolver*)0);
    if (resolvelist[ind] != (AddressResolver*)0)
        delete resolvelist[ind];
    resolvelist[ind] = rsolv;
}

/// This method establishes for a single address space, what range of constants are checked
/// as possible symbol starts, when it is not known apriori that a constant is a pointer.
/// \param range is the range of values for a single address space
void AddrSpaceManager::setInferPtrBounds(const Range& range) {
    range.getSpace()->pointerLowerBound = range.getFirst();
    range.getSpace()->pointerUpperBound = range.getLast();
}

/// Base destructor class, cleans up AddrSpace pointers which
/// must be explicited created via \e new
AddrSpaceManager::~AddrSpaceManager(void) {
    for (vector<AddrSpace*>::iterator iter = baselist.begin(); iter != baselist.end(); ++iter) {
        AddrSpace* spc = *iter;
        if (spc == (AddrSpace*)0)
            continue;
        if (spc->refcount > 1)
            spc->refcount -= 1;
        else
            delete spc;
    }
    for (int4 i = 0; i < resolvelist.size(); ++i) {
        if (resolvelist[i] != (AddressResolver*)0)
            delete resolvelist[i];
    }
    for (int4 i = 0; i < splitlist.size(); ++i)
        delete splitlist[i]; // Delete any join records
}

/// Assign a \e shortcut character to the given address space.
/// This routine makes use of the desired type of the new space
/// and info about shortcuts for spaces that already exist to
/// pick a unique and consistent character.  This method also builds
/// up a map from short to AddrSpace object.
/// \param spc is the given AddrSpace
void AddrSpaceManager::assignShortcut(AddrSpace* spc) {
    if (spc->shortcut != ' ') { // If the shortcut is already assigned
        shortcut2Space.insert(pair<int4, AddrSpace*>(spc->shortcut, spc));
        return;
    }
    char shortcut;
    switch (spc->getType()) {
        case IPTR_CONSTANT:
            shortcut = '#';
            break;
        case IPTR_PROCESSOR:
            if (spc->getName() == "register")
                shortcut = '%';
            else
                shortcut = spc->getName()[0];
            break;
        case IPTR_SPACEBASE:
            shortcut = 's';
            break;
        case IPTR_INTERNAL:
            shortcut = 'u';
            break;
        case IPTR_FSPEC:
            shortcut = 'f';
            break;
        case IPTR_JOIN:
            shortcut = 'j';
            break;
        case IPTR_IOP:
            shortcut = 'i';
            break;
        default:
            shortcut = 'x';
            break;
    }

    if (shortcut >= 'A' && shortcut <= 'Z')
        shortcut += 0x20;

    int4 collisionCount = 0;
    while (!shortcut2Space.insert(pair<int4, AddrSpace*>(shortcut, spc)).second) {
        collisionCount += 1;
        if (collisionCount > 26) {
            // Could not find a unique shortcut, but we just re-use 'z' as we
            // can always use the long form to specify the address if there are really so many
            // spaces that need to be distinguishable (in the console mode)
            spc->shortcut = 'z';
            return;
        }
        shortcut += 1;
        if (shortcut < 'a' || shortcut > 'z')
            shortcut = 'a';
    }
    spc->shortcut = (char)shortcut;
}

/// \param spc is the AddrSpace to mark
/// \param size is the (minimum) size of a near pointer in bytes
void AddrSpaceManager::markNearPointers(AddrSpace* spc, int4 size) {
    spc->setFlags(AddrSpace::has_nearpointers);
    if (spc->minimumPointerSize == 0 && spc->addressSize != size)
        spc->minimumPointerSize = size;
}

/// All address spaces have a unique name associated with them.
/// This routine retrieves the AddrSpace object based on the
/// desired name.
/// \param nm is the name of the address space
/// \return a pointer to the AddrSpace object
AddrSpace* AddrSpaceManager::getSpaceByName(const string& nm) const {
    map<string, AddrSpace*>::const_iterator iter = name2Space.find(nm);
    if (iter == name2Space.end())
        return (AddrSpace*)0;
    return (*iter).second;
}

/// All address spaces have a unique shortcut (ASCII) character
/// assigned to them. This routine retrieves an AddrSpace object
/// given a specific shortcut.
/// \param sc is the shortcut character
/// \return a pointer to an AddrSpace
AddrSpace* AddrSpaceManager::getSpaceByShortcut(char sc) const {
    map<int4, AddrSpace*>::const_iterator iter;
    iter = shortcut2Space.find(sc);
    if (iter == shortcut2Space.end())
        return (AddrSpace*)0;
    return (*iter).second;
}

/// \brief Resolve a native constant into an Address
///
/// If there is a special resolver for the AddrSpace, this is invoked, otherwise
/// basic wordsize conversion and wrapping is performed. If the address encoding is
/// partial (as in a \e near pointer) and the full encoding can be recovered, it is passed back.
/// The \e sz parameter indicates the number of bytes in constant and is used to determine if
/// the constant is a partial or full pointer encoding. A value of -1 indicates the value is
/// known to be a full encoding.
/// \param spc is the space to generate the address from
/// \param val is the constant encoding of the address
/// \param sz is the size of the constant encoding (or -1)
/// \param point is the context address (for recovering full encoding info if necessary)
/// \param fullEncoding is used to pass back the recovered full encoding of the pointer
/// \return the formal Address associated with the encoding
Address AddrSpaceManager::resolveConstant(AddrSpace* spc, uintb val, int4 sz, const Address& point,
                                          uintb& fullEncoding) const {
    int4 ind = spc->getIndex();
    if (ind < resolvelist.size()) {
        AddressResolver* resolve = resolvelist[ind];
        if (resolve != (AddressResolver*)0)
            return resolve->resolve(val, sz, point, fullEncoding);
    }
    fullEncoding = val;
    val = AddrSpace::addressToByte(val, spc->getWordSize());
    val = spc->wrapOffset(val);
    return Address(spc, val);
}

/// Get the next space in the absolute order of addresses.
/// This ordering is determined by the AddrSpace index.
/// \param spc is the pointer to the space being queried
/// \return the pointer to the next space in absolute order
AddrSpace* AddrSpaceManager::getNextSpaceInOrder(AddrSpace* spc) const {
    if (spc == (AddrSpace*)0) {
        return baselist[0];
    }
    if (spc == (AddrSpace*)~((uintp)0)) {
        return (AddrSpace*)0;
    }
    int4 index = spc->getIndex() + 1;
    while (index < baselist.size()) {
        AddrSpace* res = baselist[index];
        if (res != (AddrSpace*)0)
            return res;
        index += 1;
    }
    return (AddrSpace*)~((uintp)0);
}

/// Given a list of memory locations, the \e pieces, either find a pre-existing JoinRecord or
/// create a JoinRecord that represents the logical joining of the pieces.  The pieces must
/// be in order from most significant to least significant.
/// \param pieces if the list memory locations to be joined
/// \param logicalsize of a \e single \e piece join, or zero
/// \return a pointer to the JoinRecord
JoinRecord* AddrSpaceManager::findAddJoin(const vector<VarnodeData>& pieces, uint4 logicalsize) const

{ // Find a pre-existing split record, or create a new one corresponding to the input -pieces-
    // If -logicalsize- is 0, calculate logical size as sum of pieces
    if (pieces.size() == 0)
        throw LowlevelError("Cannot create a join without pieces");
    if ((pieces.size() == 1) && (logicalsize == 0))
        throw LowlevelError("Cannot create a single piece join without a logical size");

    uint4 totalsize;
    if (logicalsize != 0) {
        if (pieces.size() != 1)
            throw LowlevelError("Cannot specify logical size for multiple piece join");
        totalsize = logicalsize;
    } else {
        totalsize = 0;
        for (int4 i = 0; i < pieces.size(); ++i) // Calculate sum of the sizes of all pieces
            totalsize += pieces[i].size;
        if (totalsize == 0)
            throw LowlevelError("Cannot create a zero size join");
    }

    JoinRecord testnode;

    testnode.pieces = pieces;
    testnode.unified.size = totalsize;
    set<JoinRecord*, JoinRecordCompare>::const_iterator iter;
    iter = splitset.find(&testnode);
    if (iter != splitset.end()) // If already in the set
        return *iter;

    JoinRecord* newjoin = new JoinRecord();
    newjoin->pieces = pieces;

    uint4 roundsize = (totalsize + 15) & ~((uint4)0xf); // Next biggest multiple of 16

    newjoin->unified.space = joinspace;
    newjoin->unified.offset = joinallocate;
    joinallocate += roundsize;
    newjoin->unified.size = totalsize;
    splitset.insert(newjoin);
    splitlist.push_back(newjoin);
    return splitlist.back();
}

/// Given a specific \e offset into the \e join address space, recover the JoinRecord that
/// contains the offset, as a range in the \e join address space.  If there is no existing
/// record, null is returned.
/// \param offset is an offset into the join space
/// \return the JoinRecord containing that offset or null
JoinRecord* AddrSpaceManager::findJoinInternal(uintb offset) const {
    int4 min = 0;
    int4 max = splitlist.size() - 1;
    while (min <= max) { // Binary search
        int4 mid = (min + max) / 2;
        JoinRecord* rec = splitlist[mid];
        uintb val = rec->unified.offset;
        if (val + rec->unified.size <= offset)
            min = mid + 1;
        else if (val > offset)
            max = mid - 1;
        else
            return rec;
    }
    return (JoinRecord*)0;
}

/// Given a specific \e offset into the \e join address space, recover the JoinRecord that
/// lists the pieces corresponding to that offset.  The offset must originally have come from
/// a JoinRecord returned by \b findAddJoin, otherwise this method throws an exception.
/// \param offset is an offset into the join space
/// \return the JoinRecord for that offset
JoinRecord* AddrSpaceManager::findJoin(uintb offset) const {
    int4 min = 0;
    int4 max = splitlist.size() - 1;
    while (min <= max) { // Binary search
        int4 mid = (min + max) / 2;
        JoinRecord* rec = splitlist[mid];
        uintb val = rec->unified.offset;
        if (val == offset)
            return rec;
        if (val < offset)
            min = mid + 1;
        else
            max = mid - 1;
    }
    throw LowlevelError("Unlinked join address");
}

/// Set the number of passes for a specific AddrSpace before deadcode removal is allowed
/// for that space.
/// \param spc is the AddrSpace to change
/// \param delaydelta is the number of rounds to the delay should be set to
void AddrSpaceManager::setDeadcodeDelay(AddrSpace* spc, int4 delaydelta) {
    spc->deadcodedelay = delaydelta;
}

/// Mark the named space as truncated from its original size
/// \param tag is a description of the space and how it should be truncated
void AddrSpaceManager::truncateSpace(const TruncationTag& tag) {
    AddrSpace* spc = getSpaceByName(tag.getName());
    if (spc == (AddrSpace*)0)
        throw LowlevelError("Unknown space in <truncate_space> command: " + tag.getName());
    spc->truncateSpace(tag.getSize());
}

/// This handles the situation where we need to find a logical address to hold the lower
/// precision floating-point value that is stored in a bigger register
/// If the logicalsize (precision) requested matches the -realsize- of the register
/// just return the real address.  Otherwise construct a join address to hold the logical value
/// \param realaddr is the address of the real floating-point register
/// \param realsize is the size of the real floating-point register
/// \param logicalsize is the size (lower precision) size of the logical value
Address AddrSpaceManager::constructFloatExtensionAddress(const Address& realaddr, int4 realsize,
                                                         int4 logicalsize) const {
    if (logicalsize == realsize)
        return realaddr;
    vector<VarnodeData> pieces;
    pieces.emplace_back();
    pieces.back().space = realaddr.getSpace();
    pieces.back().offset = realaddr.getOffset();
    pieces.back().size = realsize;

    JoinRecord* join = findAddJoin(pieces, logicalsize);
    return join->getUnified().getAddr();
}

/// This handles the common case, of trying to find a join address given a high location and a low
/// location. This may not return an address in the \e join address space.  It checks for the case
/// where the two pieces are contiguous locations in a mappable space, in which case it just returns
/// the containing address
/// \param translate is the Translate object used to find registers
/// \param hiaddr is the address of the most significant piece to be joined
/// \param hisz is the size of the most significant piece
/// \param loaddr is the address of the least significant piece
/// \param losz is the size of the least significant piece
/// \return an address representing the start of the joined range
Address AddrSpaceManager::constructJoinAddress(const Translate* translate, const Address& hiaddr, int4 hisz,
                                               const Address& loaddr, int4 losz) const {
    spacetype hitp = hiaddr.getSpace()->getType();
    spacetype lotp = loaddr.getSpace()->getType();
    bool usejoinspace = true;
    if (((hitp != IPTR_SPACEBASE) && (hitp != IPTR_PROCESSOR)) ||
        ((lotp != IPTR_SPACEBASE) && (lotp != IPTR_PROCESSOR)))
        throw LowlevelError("Trying to join in appropriate locations");
    if ((hitp == IPTR_SPACEBASE) || (lotp == IPTR_SPACEBASE) || (hiaddr.getSpace() == getDefaultCodeSpace()) ||
        (loaddr.getSpace() == getDefaultCodeSpace()))
        usejoinspace = false;
    if (hiaddr.isContiguous(hisz, loaddr, losz)) { // If we are contiguous
        if (!usejoinspace) {                       // and in a mappable space, just return the earliest address
            if (hiaddr.isBigEndian())
                return hiaddr;
            return loaddr;
        } else { // If we are in a non-mappable (register) space, check to see if a parent register exists
            if (hiaddr.isBigEndian()) {
                if (translate->getRegisterName(hiaddr.getSpace(), hiaddr.getOffset(), (hisz + losz)).size() != 0)
                    return hiaddr;
            } else {
                if (translate->getRegisterName(loaddr.getSpace(), loaddr.getOffset(), (hisz + losz)).size() != 0)
                    return loaddr;
            }
        }
    }
    // Otherwise construct a formal JoinRecord
    vector<VarnodeData> pieces;
    pieces.emplace_back();
    pieces.emplace_back();
    pieces[0].space = hiaddr.getSpace();
    pieces[0].offset = hiaddr.getOffset();
    pieces[0].size = hisz;
    pieces[1].space = loaddr.getSpace();
    pieces[1].offset = loaddr.getOffset();
    pieces[1].size = losz;
    JoinRecord* join = findAddJoin(pieces, 0);
    return join->getUnified().getAddr();
}

/// Check if the address space allows wrapped ranges. If so, construct a \e joined address
/// out of the high address piece of the range and the low address piece.
/// \param addr is the initial address in the range
/// \param size is the number of bytes in the range
/// \return the address representing the wrapped range
Address AddrSpaceManager::constructWrappingAddress(const Address& addr, int4 size) const {
    AddrSpace* spc = addr.getSpace();
    if (!spc->isHeritaged())
        return addr; // Size is ignored
    uintb dist = spc->getHighest() - addr.getOffset() + 1;
    if (size <= dist)
        return addr;
    if (!spc->allowsWrappedRange())
        throw LowlevelError("Trying to construct memory range beyond end of address space: " + spc->getName());
    int4 sizehi = (int4)dist;
    int4 sizelo = size - sizehi;
    vector<VarnodeData> pieces;
    pieces.emplace_back();
    pieces.emplace_back();
    int4 highIndex = spc->isBigEndian() ? 0 : 1;
    pieces[highIndex].space = spc;
    pieces[highIndex].offset = addr.getOffset();
    pieces[highIndex].size = sizehi;
    pieces[1 - highIndex].space = spc;
    pieces[1 - highIndex].offset = 0;
    pieces[1 - highIndex].size = sizelo;
    JoinRecord* join = findAddJoin(pieces, 0);
    return join->getUnified().getAddr();
}

/// If an Address in the \e join AddressSpace is shifted from its original offset, it may no
/// longer have a valid JoinRecord.  The shift or size change may even make the address of
/// one of the pieces a more natural representation.  Given a new Address and size, this method
/// decides if there is a matching JoinRecord. If not it either constructs a new JoinRecord or
/// computes the address within the containing piece.  The given Address is changed if necessary
/// either to the offset corresponding to the new JoinRecord or to a normal \e non-join Address.
/// \param addr is the given Address
/// \param size is the size of the range in bytes
void AddrSpaceManager::renormalizeJoinAddress(Address& addr, int4 size) const {
    JoinRecord* joinRecord = findJoinInternal(addr.getOffset());
    if (joinRecord == (JoinRecord*)0)
        throw LowlevelError("Join address not covered by a JoinRecord");
    if (addr.getOffset() == joinRecord->unified.offset && size == joinRecord->unified.size)
        return; // JoinRecord matches perfectly, no change necessary
    int4 pos1;
    Address addr1 = joinRecord->getEquivalentAddress(addr.getOffset(), pos1);
    int4 pos2;
    Address addr2 = joinRecord->getEquivalentAddress(addr.getOffset() + (size - 1), pos2);
    if (addr2.isInvalid())
        throw LowlevelError("Join address range not covered");
    if (pos1 == pos2) {
        addr = addr1;
        return;
    }
    vector<VarnodeData> newPieces;
    int4 sizeTrunc1 = (int4)(addr1.getOffset() - joinRecord->pieces[pos1].offset);
    int4 sizeTrunc2 = joinRecord->pieces[pos2].size - (int4)(addr2.getOffset() - joinRecord->pieces[pos2].offset) - 1;

    if (pos2 < pos1) { // Little endian
        newPieces.push_back(joinRecord->pieces[pos2]);
        pos2 += 1;
        while (pos2 <= pos1) {
            newPieces.push_back(joinRecord->pieces[pos2]);
            pos2 += 1;
        }
        newPieces.back().offset = addr1.getOffset();
        newPieces.back().size -= sizeTrunc1;
        newPieces.front().size -= sizeTrunc2;
    } else {
        newPieces.push_back(joinRecord->pieces[pos1]);
        pos1 += 1;
        while (pos1 <= pos2) {
            newPieces.push_back(joinRecord->pieces[pos1]);
            pos1 += 1;
        }
        newPieces.front().offset = addr1.getOffset();
        newPieces.front().size -= sizeTrunc1;
        newPieces.back().size -= sizeTrunc2;
    }
    JoinRecord* newJoinRecord = findAddJoin(newPieces, 0);
    addr = Address(newJoinRecord->unified.space, newJoinRecord->unified.offset);
}

/// If only 1 piece remains, the VarnodeData of that piece is returned.
/// Otherwise a new JoinRecord is created and its unified VarnodeData is returned.
/// \param join is the JoinRecord to strip
/// \param index is the index of the piece to strip, which must be at the front or back
/// \return the VarnodeData corresponding to the remaining piece(s)
const VarnodeData& AddrSpaceManager::stripJoinPiece(JoinRecord* join, int4 index) const {
    int4 start, end;
    if (index == 0) {
        start = 1;
        end = join->numPieces() - 1;
    } else if (index == join->numPieces() - 1) {
        start = 0;
        end = join->numPieces() - 2;
    } else
        throw LowlevelError("Stripping middle piece from JoinRecord");
    if (start == end)
        return join->getPiece(start);
    vector<VarnodeData> newPieces;
    for (int4 i = start; i <= end; ++i)
        newPieces.push_back(join->getPiece(i));
    JoinRecord* newJoinRecord = findAddJoin(newPieces, 0);
    return newJoinRecord->unified;
}

/// The string \e must contain a hexadecimal offset.  The offset may be optionally prepended with "0x".
/// The string may optionally start with the name of the address space to associate with the offset, followed
/// by ':' to separate it from the offset.  If the name is not present, the default data space is assumed.
/// \param val is the string to parse
/// \return the parsed address
Address AddrSpaceManager::parseAddressSimple(const string& val) const {
    string::size_type col = val.find(':');
    AddrSpace* spc;
    if (col == string::npos) {
        spc = getDefaultDataSpace();
        col = 0;
    } else {
        string spcName = val.substr(0, col);
        spc = getSpaceByName(spcName);
        if (spc == (AddrSpace*)0)
            throw LowlevelError("Unknown address space: " + spcName);
        col += 1;
    }
    if (col + 2 <= val.size()) {
        if (val[col] == '0' && val[col + 1] == 'x')
            col += 2;
    }
    istringstream s(val.substr(col));
    uintb off;
    s >> hex >> off;
    return Address(spc, AddrSpace::addressToByte(off, spc->getWordSize()));
}

/// This constructs only a shell for the Translate object.  It
/// won't be usable until it is initialized for a specific processor
/// The main entry point for this is the Translate::initialize method,
/// which must be overridden by a derived class
Translate::Translate(void) {
    target_isbigendian = false;
    unique_base = 0;
    alignment = 1;
}

/// If no floating-point format objects were registered by the \b initialize method, this
/// method will fill in some suitable default formats.  These defaults are based on
/// the 4-byte and 8-byte encoding specified by the IEEE 754 standard.
void Translate::setDefaultFloatFormats(void) {
    if (floatformats.empty()) { // Default IEEE 754 float formats
        floatformats.push_back(FloatFormat(4));
        floatformats.push_back(FloatFormat(8));
    }
}

/// The pcode model for floating point encoding assumes that a
/// consistent encoding is used for all values of a given size.
/// This routine fetches the FloatFormat object given the size,
/// in bytes, of the desired encoding.
/// \param size is the size of the floating-point value in bytes
/// \return a pointer to the floating-point format
const FloatFormat* Translate::getFloatFormat(int4 size) const {
    vector<FloatFormat>::const_iterator iter;

    for (iter = floatformats.begin(); iter != floatformats.end(); ++iter) {
        if ((*iter).getSize() == size)
            return &(*iter);
    }
    return (const FloatFormat*)0;
}

/// A convenience method for passing around p-code operations via stream.
/// A single p-code operation is parsed from an \<op> element and
/// returned to the application via the PcodeEmit::dump method.
/// \param addr is the address (of the instruction) to associate with the p-code op
/// \param decoder is the stream decoder
void PcodeEmit::decodeOp(const Address& addr, Decoder& decoder) {
    OpCode opcode;
    int4 isize;
    VarnodeData outvar;
    VarnodeData invar[16];
    VarnodeData* outptr;

    uint4 elemId = decoder.openElement(ELEM_OP);
    isize = decoder.readSignedInteger(ATTRIB_SIZE);
    outptr = &outvar;
    if (isize <= 16) {
        if (isize < 0)
            throw DecoderError("Bad <op> size attribute");
        opcode = PcodeOpRaw::decode(decoder, isize, invar, &outptr);
        decoder.closeElement(elemId);
        dump(addr, opcode, outptr, invar, isize);
    } else {
        vector<VarnodeData> varStorage(isize, VarnodeData());
        opcode = PcodeOpRaw::decode(decoder, isize, varStorage.data(), &outptr);
        decoder.closeElement(elemId);
        dump(addr, opcode, outptr, varStorage.data(), isize);
    }
}

} // namespace ghidra
