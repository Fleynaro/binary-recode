// Module purpose: hold the current path's register, unique and memory facts for
// SymbolicPropogator. Facts are byte-addressed so partial register writes replace
// only overlapping bytes; full-width values are reconstructed in processor order.
export module analyzers_new.VarnodeContext;
import std;
import analyzers_new.model;
import analyzers_new.BigInteger;
import analyzers_new.VarnodeValue;

export namespace ghidra::program::util {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::lang;
using namespace ghidra::program::model::pcode;
using java::math::BigInteger;

/// Flow-local p-code register and byte-storage value state.
class VarnodeContext final {
    /// Byte key retains the encoded address-space identity used by raw Varnode.
    using ByteKey = std::pair<std::int32_t, std::int64_t>;
    /// Current path facts, copied when a saved flow branches.
    std::map<ByteKey, std::uint8_t> bytes_;
    /// Borrowed Program owns memory, language and address-space lifetimes.
    Program& program_;
    /// Address used for memory trust-distance decisions and callback lookups.
    AddressPtr currentAddress_;
    /// Current instruction retained only during synchronous callback dispatch.
    InstructionPtr currentInstruction_;

    /// Select byte order for a register or memory varnode.
    /// @param varnode Storage whose address-space role selects its language register.
    /// @return Register-specific order when mapped, otherwise Program memory order.
    bool isBigEndian(const VarnodePtr& varnode) const {
        auto reg = program_.getRegister(varnode);
        return reg ? reg->isBigEndian() : program_.getMemory().isBigEndian();
    }

public:
    /// Construct empty path state for a Program; caller owns Program lifetime.
    /// @param program Program supplying memory and register mappings.
    explicit VarnodeContext(Program& program) : program_(program) {}

    /// Read the Program to which the state belongs.
    /// @return Borrowed Program valid for this context's lifetime.
    Program& getProgram() const { return program_; }

    /// Bind the instruction whose operations and evaluator callbacks are active.
    /// @param instruction Current instruction or null when no callback is active.
    void setCurrentInstruction(InstructionPtr instruction) { currentInstruction_ = std::move(instruction); }

    /// Read the current instruction.
    /// @return Retained instruction or null outside instruction evaluation.
    InstructionPtr getCurrentInstruction() const { return currentInstruction_; }

    /// Set the active instruction address for memory and path queries.
    /// @param address Address currently being processed.
    void setCurrentAddress(AddressPtr address) { currentAddress_ = std::move(address); }

    /// Read the active instruction address.
    /// @return Retained current address or null before flow starts.
    AddressPtr getCurrentAddress() const { return currentAddress_; }

    /// Resolve a p-code input from constants, path facts, or initialized scalar memory.
    /// @param varnode Raw input storage from the current PcodeOp.
    /// @param signedValue Interpret the resulting bit pattern as signed when consumed.
    /// @param trustWritableMemory Permit backing reads from blocks with write permission.
    /// @return Known width-bounded value, or explicit unknown when unavailable/unsupported.
    /// An inaccessible or partial memory read remains unknown rather than becoming zero.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/VarnodeContext.java
    VarnodeValue getValue(const VarnodePtr& varnode, bool signedValue = false,
        bool trustWritableMemory = false) const {
        if (!varnode || !VarnodeValue::validSize(varnode->getSize())) return VarnodeValue::unknown(varnode ? varnode->getSize() : 0);
        if (varnode->isConstant()) return VarnodeValue::constant(static_cast<std::uint64_t>(varnode->getOffset()), varnode->getSize());
        std::uint64_t result = 0;
        bool complete = true;
        auto bigEndian = isBigEndian(varnode);
        for (std::int32_t index = 0; index < varnode->getSize(); ++index) {
            auto address = varnode->getAddress()->addWrapSpace(index);
            auto byte = bytes_.find({varnode->getSpace(), address->getOffset()});
            if (byte == bytes_.end()) { complete = false; break; }
            auto shift = static_cast<std::uint32_t>((bigEndian ? varnode->getSize() - index - 1 : index) * 8);
            result |= static_cast<std::uint64_t>(byte->second) << shift;
        }
        if (!complete && varnode->isAddress()) {
            auto address = varnode->getAddress();
            auto block = program_.getMemory().getBlock(address);
            if (!block || !block->isRead() || (block->isWrite() && !trustWritableMemory))
                return VarnodeValue::unknown(varnode->getSize());
            std::array<std::int8_t, 8> storage{};
            try {
                if (program_.getMemory().getBytes(address, std::span<std::int8_t>(storage.data(), static_cast<std::size_t>(varnode->getSize()))) != varnode->getSize())
                    return VarnodeValue::unknown(varnode->getSize());
            }
            catch (const std::exception&) { return VarnodeValue::unknown(varnode->getSize()); }
            result = 0;
            for (std::int32_t index = 0; index < varnode->getSize(); ++index) {
                auto shift = static_cast<std::uint32_t>((bigEndian ? varnode->getSize() - index - 1 : index) * 8);
                result |= static_cast<std::uint64_t>(static_cast<std::uint8_t>(storage[static_cast<std::size_t>(index)])) << shift;
            }
            complete = true;
        }
        if (!complete) return VarnodeValue::unknown(varnode->getSize());
        auto value = VarnodeValue::constant(result, varnode->getSize());
        return signedValue ? VarnodeValue::constant(static_cast<std::uint64_t>(value.getSignedBits()), varnode->getSize()) : value;
    }

    /// Read a processor register value through its language-defined storage range.
    /// @param reg Register descriptor whose bytes are tracked by this context.
    /// @param signedValue Request signed width interpretation.
    /// @return Exact constant when every register byte is known; otherwise null.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/VarnodeContext.java
    std::optional<BigInteger> getValue(const RegisterPtr& reg, bool signedValue) const {
        if (!reg || !VarnodeValue::validSize(reg->getMinimumByteSize())) return std::nullopt;
        auto value = getValue(std::make_shared<Varnode>(reg->getAddress(), reg->getMinimumByteSize()), signedValue);
        if (!value.isKnown()) return std::nullopt;
        if (signedValue) return BigInteger::valueOf(value.getSignedBits());
        return BigInteger::valueOf(std::bit_cast<std::int64_t>(value.getUnsignedBits()));
    }

    /// Write an output fact, replacing only bytes covered by its destination varnode.
    /// @param output P-code output storage; null outputs such as STORE are ignored.
    /// @param value Known constant or explicit unknown result.
    /// @return No value; mutation is confined to this flow context.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/VarnodeContext.java
    void putValue(const VarnodePtr& output, const VarnodeValue& value) {
        if (!output || !VarnodeValue::validSize(output->getSize())) return;
        for (std::int32_t index = 0; index < output->getSize(); ++index) {
            auto address = output->getAddress()->addWrapSpace(index);
            bytes_.erase({output->getSpace(), address->getOffset()});
        }
        if (!value.isKnown()) return;
        auto bigEndian = isBigEndian(output);
        for (std::int32_t index = 0; index < output->getSize(); ++index) {
            auto address = output->getAddress()->addWrapSpace(index);
            auto shift = static_cast<std::uint32_t>((bigEndian ? output->getSize() - index - 1 : index) * 8);
            bytes_[{output->getSpace(), address->getOffset()}] = static_cast<std::uint8_t>(value.getUnsignedBits() >> shift);
        }
    }

    /// Replace all known register/temporary/memory facts with a saved path snapshot.
    /// @param snapshot Value state copied at a conditional branch or saved flow.
    void restoreValues(const VarnodeContext& snapshot) { bytes_ = snapshot.bytes_; }

    /// Invalidate register facts after an opaque call whose calling convention is unavailable.
    /// Memory and unique facts remain intact because a call's register clobbers do not imply stores.
    void clearRegisterValues() {
        auto& factory = program_.getAddressFactory();
        std::erase_if(bytes_, [&factory](const auto& entry) {
            auto* space = factory.getAddressSpace(entry.first.first);
            return space != nullptr && space->isRegisterSpace();
        });
    }

    /// Create a standalone snapshot of the current known-byte state.
    /// @return Independent context copy retaining the same borrowed Program.
    VarnodeContext snapshot() const { return *this; }
};
}
