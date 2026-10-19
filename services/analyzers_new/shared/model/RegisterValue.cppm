/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: Transfer Ghidra's mask/value register representation byte for
// byte. The first half is the validity mask and the second half the value, both
// big-endian in the base register. Arbitrary-width values remain exact; subfield
// extraction, shared register identity, and mutable toBytes array semantics are
// preserved rather than replaced with a native fixed-width integer.
export module analyzers_new.model:RegisterValue;
import std;
export import :Register;
import analyzers_new.BigInteger;
import analyzers_new.AssertException;

export namespace ghidra::program::model::lang {
using java::math::BigInteger;
using ghidra::util::exception::AssertException;
class RegisterValue;
/// Nullable Java register-value object identity, retained through shared ownership.
using RegisterValuePtr = std::shared_ptr<RegisterValue>;

/// Register bits and validity bits stored relative to the exact source base register.
class RegisterValue : public std::enable_shared_from_this<RegisterValue> {
    /// Inclusive mask bits from an internal MSB-relative byte index through its LSB.
    static constexpr std::array<std::int32_t, 9> START_BYTE_MASK = {0xff,0x7f,0x3f,0x1f,0x0f,0x07,0x03,0x01,0};
    /// Inclusive mask bits from an internal byte MSB through the selected bit index.
    static constexpr std::array<std::int32_t, 8> END_BYTE_MASK = {0x80,0xc0,0xe0,0xf0,0xf8,0xfc,0xfe,0xff};
    /// Source mutable [mask bytes][value bytes] array in base-register big-endian order.
    std::vector<std::int8_t> bytes;
    /// Least significant selected bit in the base register.
    std::int32_t startBit;
    /// Most significant selected bit in the base register, inclusive.
    std::int32_t endBit;
    /// Source `register` field; trailing underscore avoids the C++ reserved keyword.
    RegisterPtr register_;

    /// Narrow an integer to a Java byte without implementation-defined signed conversion.
    /// @param value Integer whose low eight bits are retained.
    /// @return Signed byte with the original low-bit pattern.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (Java byte conversion)
    static std::int8_t byte(std::int32_t value) { return std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(value)); }
    /// Obtain this exact Java-like value object for source return-this branches.
    /// @return Shared owner; identity-returning operations require shared construction.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (C++ ownership bridge)
    RegisterValuePtr self() const { return std::const_pointer_cast<RegisterValue>(shared_from_this()); }
    /// Intersect both halves with the source register's base mask.
    /// @param baseMask Mask whose size must equal one field of bytes.
    /// @throws AssertException For an internal base-mask size mismatch.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    void applyRegisterMask(const std::vector<std::int8_t>& baseMask) {
        if (baseMask.size() != bytes.size()/2) throw AssertException();
        auto valueOffset = baseMask.size();
        for (std::size_t i = 0; i < baseMask.size(); ++i) {
            bytes[i] = byte(bytes[i] & baseMask[i]);
            bytes[valueOffset+i] = byte(bytes[valueOffset+i] & baseMask[i]);
        }
    }
    /// Clone/resize a source [mask][value] array with context-left/ordinary-right alignment.
    /// @param baseRegister Base descriptor whose mask determines the target field length.
    /// @param input Original array; never mutated by constructor adjustment.
    /// @return Independent resized byte array, including the source all-ones growth fill.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    static std::vector<std::int8_t> adjustBytes(const RegisterPtr& baseRegister, const std::vector<std::int8_t>& input) {
        auto oldSize = static_cast<std::int32_t>(input.size());
        const auto& baseMask = baseRegister->getBaseMask();
        auto newSize = static_cast<std::int32_t>(baseMask.size()*2);
        if (oldSize == newSize) return input;
        std::vector<std::int8_t> newBytes(static_cast<std::size_t>(newSize));
        bool isContext = baseRegister->isProcessorContext();
        auto oldFieldLen = oldSize/2;
        auto newFieldLen = static_cast<std::int32_t>(baseMask.size());
        auto keepLen = oldSize < newSize ? oldFieldLen : newFieldLen;
        std::int32_t oldValIndex, newValIndex, oldMaskIndex, newMaskIndex;
        if (isContext) {
            oldValIndex = oldFieldLen;
            newValIndex = newFieldLen;
            oldMaskIndex = 0;
            newMaskIndex = 0;
        }
        else {
            oldValIndex = oldSize-keepLen;
            newValIndex = newSize-keepLen;
            oldMaskIndex = oldFieldLen-keepLen;
            newMaskIndex = newFieldLen-keepLen;
        }
        auto maskFill = newMaskIndex;
        for (std::int32_t i = 0; i < keepLen; ++i) {
            auto maskByte = input.at(static_cast<std::size_t>(oldMaskIndex++));
            if (maskByte != -1) maskFill = 0;
            newBytes.at(static_cast<std::size_t>(newValIndex++)) = byte(input.at(static_cast<std::size_t>(oldValIndex++)) & maskByte);
            newBytes.at(static_cast<std::size_t>(newMaskIndex++)) = maskByte;
        }
        for (std::int32_t i = 0; i < maskFill; ++i) newBytes.at(static_cast<std::size_t>(i)) = -1;
        return newBytes;
    }
    /// Require base-register object identity, rather than descriptor value equality.
    /// @param reg Descriptor whose exact base identity must match.
    /// @throws std::invalid_argument When source register bases differ.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    void checkBaseRegister(const RegisterPtr& reg) const {
        auto baseRegister = register_->getBaseRegister();
        if (reg->getBaseRegister() != baseRegister)
            throw std::invalid_argument("Register " + reg->getName() + " does not share common base register " + baseRegister->getName());
    }
    /// Read one value bit using internal MSB-relative bit numbering.
    /// @param bitIndex Selected value bit index, zero at the base-register MSB.
    /// @return Zero or one, independent of its validity-mask bit.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    std::int32_t getBit(std::int32_t bitIndex) const {
        auto byteIndex = bitIndex/8;
        auto bitInByte = bitIndex%8;
        std::int32_t value = bytes.at(static_cast<std::size_t>(byteIndex)+bytes.size()/2);
        value &= START_BYTE_MASK.at(static_cast<std::size_t>(bitInByte)) & END_BYTE_MASK.at(static_cast<std::size_t>(bitInByte));
        if (value == 0) return 0;
        return 1;
    }
    /// Test validity bits in the source-selected inclusive subregister interval.
    /// @return True when every selected mask bit is set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    bool isMaskOn() const {
        auto totalBitLength = static_cast<std::int32_t>(bytes.size()*4);
        auto start = totalBitLength-endBit-1;
        auto end = totalBitLength-startBit-1;
        auto startByte = start/8;
        auto endByte = end/8;
        auto bitInStartByte = start%8;
        auto bitInEndByte = end%8;
        if (startByte == endByte) {
            auto mask = START_BYTE_MASK.at(static_cast<std::size_t>(bitInStartByte)) & END_BYTE_MASK.at(static_cast<std::size_t>(bitInEndByte));
            return (bytes.at(static_cast<std::size_t>(startByte)) & mask) == mask;
        }
        if ((bytes.at(static_cast<std::size_t>(startByte)) & START_BYTE_MASK.at(static_cast<std::size_t>(bitInStartByte))) != START_BYTE_MASK.at(static_cast<std::size_t>(bitInStartByte))) return false;
        if ((bytes.at(static_cast<std::size_t>(endByte)) & END_BYTE_MASK.at(static_cast<std::size_t>(bitInEndByte))) != END_BYTE_MASK.at(static_cast<std::size_t>(bitInEndByte))) return false;
        for (auto i = startByte+1; i < endByte; ++i) if (bytes.at(static_cast<std::size_t>(i)) != -1) return false;
        return true;
    }
    /// Retain the source helper that tests the complete mask half, including unused bits.
    /// @param input Source [mask][value] array.
    /// @return True only when every mask byte is 0xff.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    static bool isMaskAllOn(const std::vector<std::int8_t>& input) {
        auto cnt = input.size()/2;
        for (std::size_t i = 0; i < cnt; ++i) if (input[i] != -1) return false;
        return true;
    }

public:
    /// Construct an entirely unknown value for the selected source register.
    /// @param reg Source `register` parameter; descriptor must have shared graph ownership.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    explicit RegisterValue(RegisterPtr reg) : register_(std::move(reg)) {
        startBit = register_->getLeastSignificantBitInBaseRegister();
        endBit = startBit+register_->getBitLength()-1;
        const auto& mask = register_->getBaseMask();
        bytes.resize(mask.size()*2);
    }
    /// Construct a fully valid selected register value with exact source sign extension.
    /// @param reg Source `register` descriptor, possibly a subregister.
    /// @param value Mathematical value shifted into the base-register bit interval.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    RegisterValue(RegisterPtr reg, BigInteger value) : register_(std::move(reg)) {
        const auto& mask = register_->getBaseMask();
        startBit = register_->getLeastSignificantBitInBaseRegister();
        endBit = startBit+register_->getBitLength()-1;
        value = value.shiftLeft(startBit);
        auto valueBytes = value.toByteArray();
        auto lengthDiff = static_cast<std::int32_t>(mask.size())-static_cast<std::int32_t>(valueBytes.size());
        std::int8_t signextend = value.signum() < 0 ? -1 : 0;
        bytes.resize(mask.size()*2);
        auto n = mask.size();
        for (std::size_t i = 0; i < mask.size(); ++i) {
            bytes[i] = mask[i];
            auto valueByteIndex = static_cast<std::int32_t>(i)-lengthDiff;
            // Preserve the source unmasked sign-extension branch exactly.
            bytes[i+n] = valueByteIndex >= 0 ? byte(valueBytes.at(static_cast<std::size_t>(valueByteIndex)) & mask[i]) : signextend;
        }
    }
    /// Construct a selected value with an explicit source validity mask.
    /// @param reg Source `register` descriptor.
    /// @param value Value bits before base-register positioning.
    /// @param mask Validity bits before base-register positioning.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    RegisterValue(RegisterPtr reg, BigInteger value, const BigInteger& mask)
        : RegisterValue(std::move(reg), std::move(value)) {
        auto maskBytes = mask.shiftLeft(startBit).toByteArray();
        auto baseMaskLen = static_cast<std::int32_t>(bytes.size()/2);
        auto maskIndex = static_cast<std::int32_t>(maskBytes.size())-1;
        for (auto i = baseMaskLen-1; i >= 0; --i, --maskIndex) {
            bytes[static_cast<std::size_t>(i)] = maskIndex < 0 ? 0 : maskBytes.at(static_cast<std::size_t>(maskIndex));
            bytes[static_cast<std::size_t>(baseMaskLen+i)] = byte(bytes[static_cast<std::size_t>(baseMaskLen+i)] & bytes[static_cast<std::size_t>(i)]);
        }
    }
    /// Construct from an independently cloned/resized source mask/value byte array.
    /// @param reg Source `register` descriptor specifying the selected bit interval.
    /// @param input Source `bytes` array, copied before normalization and masking.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    RegisterValue(RegisterPtr reg, const std::vector<std::int8_t>& input) : register_(std::move(reg)) {
        bytes = adjustBytes(register_->getBaseRegister(), input);
        applyRegisterMask(register_->getBaseMask());
        startBit = register_->getLeastSignificantBitInBaseRegister();
        endBit = startBit+register_->getBitLength()-1;
    }
    /// Retain original runtime-class equality for possible subclasses.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (C++ runtime type bridge)
    virtual ~RegisterValue() = default;
    /// Read the exact retained descriptor identity.
    /// @return Original register shared owner, not a value-equivalent replacement.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    RegisterPtr getRegister() const { return register_; }
    /// Merge valid bits with the other value taking precedence where its mask is set.
    /// @param otherValue Nullable same-base value; null returns this identity.
    /// @return New value, relative to the base if descriptor identities differ.
    /// @throws std::invalid_argument When base-register identities differ.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    RegisterValuePtr combineValues(const RegisterValuePtr& otherValue) {
        if (otherValue == nullptr) return self();
        checkBaseRegister(otherValue->register_);
        auto baseRegister = register_->getBaseRegister();
        auto resultRegister = register_;
        if (register_ != otherValue->getRegister()) resultRegister = baseRegister;
        std::vector<std::int8_t> resultBytes(otherValue->bytes.size());
        auto n = bytes.size()/2;
        for (std::size_t i = 0; i < n; ++i) {
            std::int32_t mask = otherValue->bytes[i];
            auto clearMask = ~mask;
            resultBytes[n+i] = byte((otherValue->bytes[n+i] & mask) | (bytes[n+i] & clearMask));
            resultBytes[i] = byte(bytes[i] | otherValue->bytes[i]);
        }
        return std::make_shared<RegisterValue>(resultRegister, resultBytes);
    }
    /// Reinterpret this masked value in terms of its exact base descriptor.
    /// @return Newly constructed base-register value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    RegisterValuePtr getBaseRegisterValue() { return std::make_shared<RegisterValue>(register_->getBaseRegister(), bytes); }
    /// Extract valid mask bits after applying the selected register's base mask.
    /// @return Independent big-endian validity byte array.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    std::vector<std::int8_t> getBaseValueMask() const {
        const auto& mask = register_->getBaseMask();
        std::vector<std::int8_t> valueMask(mask.size());
        for (std::size_t i = 0; i < mask.size(); ++i) valueMask[i] = byte(mask[i] & bytes[i]);
        return valueMask;
    }
    /// Read validity bits shifted down into the selected register's value coordinates.
    /// @return Nonnegative arbitrary-width validity mask.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    BigInteger getValueMask() const { auto mask = getBaseValueMask(); return BigInteger(1, mask).shiftRight(startBit); }
    /// Assign another masked value into one source subregister.
    /// @param subRegister Descriptor sharing this exact base identity.
    /// @param value Source value/mask interpreted in the selected subregister.
    /// @return Combined value retaining all unaffected bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    RegisterValuePtr assign(const RegisterPtr& subRegister, const RegisterValuePtr& value) {
        checkBaseRegister(subRegister);
        auto otherValue = std::make_shared<RegisterValue>(subRegister, value->getUnsignedValueIgnoreMask(), value->getValueMask());
        return combineValues(otherValue);
    }
    /// Assign a fully valid mathematical value into one source subregister.
    /// @param subRegister Descriptor sharing this exact base identity.
    /// @param value New selected value bits.
    /// @return Combined value retaining all unaffected bits.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    RegisterValuePtr assign(const RegisterPtr& subRegister, const BigInteger& value) {
        checkBaseRegister(subRegister);
        auto otherValue = std::make_shared<RegisterValue>(subRegister, value);
        return combineValues(otherValue);
    }
    /// Clear validity and value bits selected by the caller's base-relative mask.
    /// @param mask Byte mask whose length equals one source field.
    /// @return New value with matching selected bits cleared in both halves.
    /// @throws std::invalid_argument When the mask byte length differs.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    RegisterValuePtr clearBitValues(const std::vector<std::int8_t>& mask) {
        if (mask.size() != bytes.size()/2) throw std::invalid_argument("Mask length must be the same length as this objects mask");
        std::vector<std::int8_t> resultBytes(bytes.size());
        auto n = mask.size();
        for (std::size_t i = 0; i < n; ++i) {
            auto clearMask = ~static_cast<std::int32_t>(mask[i]);
            resultBytes[n+i] = byte(bytes[n+i] & clearMask);
            resultBytes[i] = byte(bytes[i] & clearMask);
        }
        return std::make_shared<RegisterValue>(register_, resultBytes);
    }
    /// Expose the actual source byte array, including permitted external mutation.
    /// @return Borrowed mutable array whose lifetime matches this value object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    std::vector<std::int8_t>& toBytes() { return bytes; }
    /// Preserve the original Java Arrays.hashCode and wrapping field combination.
    /// @return Source signed 32-bit hash, including register-offset hash.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    std::int32_t hashCode() const {
        std::uint32_t arrayHash = 1;
        for (auto b : bytes) arrayHash = 31U*arrayHash + static_cast<std::uint32_t>(static_cast<std::int32_t>(b));
        std::uint32_t result = 1;
        result = 31U*result + static_cast<std::uint32_t>(register_->hashCode());
        result = 31U*result + arrayHash;
        result = 31U*result + static_cast<std::uint32_t>(startBit);
        result = 31U*result + static_cast<std::uint32_t>(endBit);
        return std::bit_cast<std::int32_t>(result);
    }
    /// Compare source object class, exact register identity, and complete stored bytes.
    /// @param obj Nullable register-value object.
    /// @return True only for the original Java value-equality criteria.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    bool equals(const RegisterValuePtr& obj) const {
        if (obj == nullptr) return false;
        if (obj.get() == this) return true;
        if (typeid(*obj) != typeid(*this)) return false;
        return register_ == obj->register_ && bytes == obj->bytes;
    }
    /// Render full mask and value bytes with the original lowercase hexadecimal form.
    /// @return Source debug representation without removing leading zeros.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    std::string toString() const {
        constexpr std::string_view hex = "0123456789abcdef";
        auto len = bytes.size()/2;
        std::string maskStr, valStr;
        for (std::size_t i = 0; i < len; ++i) {
            auto mask = static_cast<std::uint8_t>(bytes[i]);
            auto val = static_cast<std::uint8_t>(bytes[len+i]);
            maskStr.push_back(hex[mask>>4]); maskStr.push_back(hex[mask&15]);
            valStr.push_back(hex[val>>4]); valStr.push_back(hex[val&15]);
        }
        return "RegisterValue(" + register_->getName() + "): mask=0x" + maskStr + " value=0x" + valStr;
    }
    /// Retain the source's public selected-mask validation algorithm separately from isMaskOn.
    /// @return True when the complete selected register value is valid.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    bool hasValue() const {
        auto totalBitLength = static_cast<std::int32_t>(bytes.size()*4);
        auto start = totalBitLength-endBit-1;
        auto end = totalBitLength-startBit-1;
        auto startByte = start/8;
        auto endByte = end/8;
        auto bitInStartByte = start%8;
        auto bitInEndByte = end%8;
        if (startByte == endByte) {
            auto mask = START_BYTE_MASK.at(static_cast<std::size_t>(bitInStartByte)) & END_BYTE_MASK.at(static_cast<std::size_t>(bitInEndByte));
            return (bytes.at(static_cast<std::size_t>(startByte)) & mask) == mask;
        }
        if ((bytes.at(static_cast<std::size_t>(startByte)) & START_BYTE_MASK.at(static_cast<std::size_t>(bitInStartByte))) != START_BYTE_MASK.at(static_cast<std::size_t>(bitInStartByte))) return false;
        if ((bytes.at(static_cast<std::size_t>(endByte)) & END_BYTE_MASK.at(static_cast<std::size_t>(bitInEndByte))) != END_BYTE_MASK.at(static_cast<std::size_t>(bitInEndByte))) return false;
        for (auto i = startByte+1; i < endByte; ++i) if (bytes.at(static_cast<std::size_t>(i)) != -1) return false;
        return true;
    }
    /// Read a complete valid selected value as nonnegative arbitrary precision.
    /// @return Null when any selected validity bit is absent.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    std::optional<BigInteger> getUnsignedValue() const { if (isMaskOn()) return getUnsignedValueIgnoreMask(); return std::nullopt; }
    /// Extract selected value bits without requiring their mask to be complete.
    /// @return Nonnegative exact integer; invalid bits retain the source stored representation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    BigInteger getUnsignedValueIgnoreMask() const {
        auto totalBitLength = static_cast<std::int32_t>(bytes.size()*4);
        auto start = totalBitLength-endBit-1;
        auto end = totalBitLength-startBit-1;
        auto numBits = end-start+1;
        auto size = (end-start)/8+1;
        std::int32_t extraBytes = 0;
        if (size*8 == numBits && getBit(start) == 1) extraBytes = 1;
        std::vector<std::int8_t> result(static_cast<std::size_t>(size+extraBytes));
        auto endByte = end/8+static_cast<std::int32_t>(bytes.size()/2);
        auto bitInEndByte = end%8;
        auto lowShift = 7-bitInEndByte;
        auto highShift = bitInEndByte+1;
        auto highByteMask = START_BYTE_MASK.at(static_cast<std::size_t>(size*8-(end-start+1)));
        for (auto i = size-1; i >= 0; --i) {
            auto lowPart = static_cast<std::uint32_t>(bytes.at(static_cast<std::size_t>(endByte)) & END_BYTE_MASK.at(static_cast<std::size_t>(bitInEndByte))) >> lowShift;
            auto highPart = (bytes.at(static_cast<std::size_t>(endByte-1)) & START_BYTE_MASK.at(static_cast<std::size_t>(bitInEndByte+1))) << highShift;
            result[static_cast<std::size_t>(i+extraBytes)] = byte(highPart | static_cast<std::int32_t>(lowPart));
            if (i == 0) result[static_cast<std::size_t>(i+extraBytes)] = byte(result[static_cast<std::size_t>(i+extraBytes)] & highByteMask);
            --endByte;
        }
        return BigInteger(result);
    }
    /// Read a complete valid selected value as a signed arbitrary-width integer.
    /// @return Null when any selected validity bit is absent.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    std::optional<BigInteger> getSignedValue() const { if (isMaskOn()) return getSignedValueIgnoreMask(); return std::nullopt; }
    /// Extract selected bits with source sign extension, independently of mask completeness.
    /// @return Exact selected signed value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    BigInteger getSignedValueIgnoreMask() const {
        auto totalBitLength = static_cast<std::int32_t>(bytes.size()*4);
        auto start = totalBitLength-endBit-1;
        auto end = totalBitLength-startBit-1;
        auto size = (end-start)/8+1;
        std::vector<std::int8_t> result(static_cast<std::size_t>(size));
        auto endByte = end/8+static_cast<std::int32_t>(bytes.size()/2);
        auto bitInEndByte = end%8;
        auto lowShift = 7-bitInEndByte;
        auto highShift = bitInEndByte+1;
        for (auto i = size-1; i >= 0; --i) {
            auto lowPart = static_cast<std::uint32_t>(bytes.at(static_cast<std::size_t>(endByte)) & END_BYTE_MASK.at(static_cast<std::size_t>(bitInEndByte))) >> lowShift;
            auto highPart = (bytes.at(static_cast<std::size_t>(endByte-1)) & START_BYTE_MASK.at(static_cast<std::size_t>(bitInEndByte+1))) << highShift;
            result[static_cast<std::size_t>(i)] = byte(highPart | static_cast<std::int32_t>(lowPart));
            if (i == 0) {
                auto highIndex = static_cast<std::size_t>(size*8-(end-start+1));
                if (getBit(start) == 1) result[static_cast<std::size_t>(i)] = byte(result[static_cast<std::size_t>(i)] | END_BYTE_MASK.at(highIndex));
                else result[static_cast<std::size_t>(i)] = byte(result[static_cast<std::size_t>(i)] & START_BYTE_MASK.at(highIndex));
            }
            --endByte;
        }
        return BigInteger(result);
    }
    /// Test all base-relative mask bytes, matching the original broad mask query.
    /// @return True if any mask byte is nonzero, including bits outside a selected subfield.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    bool hasAnyValue() const { auto byteLength = bytes.size()/2; for (std::size_t i = 0; i < byteLength; ++i) if (bytes[i] != 0) return true; return false; }
    /// Reinterpret this value for another descriptor sharing its exact base identity.
    /// @param newRegister Descriptor whose selected bits will be extracted.
    /// @return This identity for the same descriptor, otherwise a newly masked object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java
    RegisterValuePtr getRegisterValue(const RegisterPtr& newRegister) {
        if (register_ == newRegister) return self();
        checkBaseRegister(newRegister);
        return std::make_shared<RegisterValue>(newRegister, bytes);
    }
};
}
