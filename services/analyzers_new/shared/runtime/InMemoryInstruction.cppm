// Module purpose: promote one Sleigh decoded snapshot to a mutable analyzer-facing Instruction.
// It preserves original bytes, operands, flow classification and p-code order while routing every reference change
// through the owning Program's graph so listings and analyzers observe one identity.
export module analyzers_new.runtime:InMemoryInstruction;
import std;
import analyzers_new.model;
import analyzers_new.reference_types;
import analyzers_new.PcodeOp;
import analyzers_new.JavaHashSet;
import recode.core.address;
import recode.core.decoded_instruction;
import recode.core.operand;
import recode.core.scalar;
import recode.core.storage_location;

export namespace ghidra::program::model::listing {

/// Mutable listing instruction backed by an immutable portable Sleigh decode result.
class InMemoryInstruction final : public Instruction {
    /// Owning Program retaining every manager touched by this code unit.
    Program* program_;
    /// Stable instruction start address.
    address::AddressPtr address_;
    /// Decoded metadata and compact raw p-code retained until a caller requests source-model operations.
    mutable recode::core::DecodedInstruction decoded_;
    /// Processor flow singleton selected when the decode is materialized.
    const symbol::FlowType* decodedFlow_;
    /// Serialized source flow override, initially NONE.
    const FlowOverride* override_ = &FlowOverride::NONE;
    /// Explicit fallthrough override distinguishes unset from an explicit null target.
    bool fallThroughOverrideSet_{};
    /// Explicit fallthrough override target; null intentionally removes fallthrough.
    address::AddressPtr fallThroughOverride_;
    /// Converted p-code cached after first use so operation/varnode identity remains stable.
    mutable std::vector<pcode::PcodeOpPtr> pcode_;
    /// Serializes first-use conversion across concurrent analysis callbacks.
    mutable std::once_flag pcodeOnce_;
    /// Owning Program is notified only for an actual effective flow override change, avoiding whole-list scans.
    std::function<void(Instruction&, const FlowOverride&, const FlowOverride&)> flowOverrideChanged_;

    /// Convert one Sleigh storage location into the Program's exact source namespace.
    /// @param location Portable storage offset and space.
    /// @return Source raw varnode with original byte width.
    pcode::VarnodePtr varnode(const recode::core::StorageLocation& location) const {
        auto* space = program_->getAddressFactory().getAddressSpace(location.space.name());
        if (!space) throw std::logic_error("Sleigh emitted an address space absent from the Program: " + location.space.name());
        auto address = space->getAddress(std::bit_cast<std::int64_t>(location.offset));
        if (location.size > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()))
            throw std::out_of_range("Sleigh varnode width exceeds the listing model");
        return std::make_shared<pcode::Varnode>(address, static_cast<std::int32_t>(location.size));
    }

    /// Materialize an immutable decoder flow kind as the matching source singleton.
    /// @param flow Decoded flow behavior and independent terminal/fallthrough flags.
    /// @return Source FlowType identity used by the override and analyzer algorithms.
    static const symbol::FlowType& flowType(const recode::core::DecodedFlowInfo& flow) {
        using Kind = recode::core::FlowKind;
        switch (flow.kind) {
        case Kind::none: return flow.terminal ? symbol::RefType::TERMINATOR : symbol::RefType::FALL_THROUGH;
        case Kind::branch:
            // Core terminal means no sequential decode; an ordinary BRANCH is not source JUMP_TERMINATOR.
            // Keeping those meanings separate also preserves direct CALL_RETURN overrides.
            return symbol::RefType::UNCONDITIONAL_JUMP;
        case Kind::conditional_branch:
            if (flow.terminal) return symbol::RefType::CONDITIONAL_TERMINATOR;
            return symbol::RefType::CONDITIONAL_JUMP;
        case Kind::conditional_call:
            return flow.terminal ? symbol::RefType::CONDITIONAL_CALL_TERMINATOR : symbol::RefType::CONDITIONAL_CALL;
        case Kind::call: return flow.terminal ? symbol::RefType::CALL_TERMINATOR : symbol::RefType::UNCONDITIONAL_CALL;
        case Kind::indirect_branch:
            // BRANCHIND ends this decode block but remains a computed jump, not a return/call terminator.
            return flow.has_fallthrough ? symbol::RefType::CONDITIONAL_COMPUTED_JUMP : symbol::RefType::COMPUTED_JUMP;
        case Kind::indirect_call:
            return flow.terminal ? symbol::RefType::COMPUTED_CALL_TERMINATOR : symbol::RefType::COMPUTED_CALL;
        case Kind::return_op: return symbol::RefType::TERMINATOR;
        }
        throw std::logic_error("Sleigh returned an unknown flow kind");
    }

    /// Select the source memory-reference singleton corresponding to effective flow properties.
    /// @param flow Effective call/jump/terminal classification after override.
    /// @return Exact RefType singleton for any rewritten flow destination.
    static const symbol::RefType& referenceType(const symbol::FlowType& flow) {
        if (flow.isCall()) {
            if (flow.isTerminal()) {
                if (flow.isComputed()) return symbol::RefType::COMPUTED_CALL_TERMINATOR;
                return flow.isConditional() ? symbol::RefType::CONDITIONAL_CALL_TERMINATOR : symbol::RefType::CALL_TERMINATOR;
            }
            if (flow.isConditional()) return flow.isComputed()
                ? symbol::RefType::CONDITIONAL_COMPUTED_CALL : symbol::RefType::CONDITIONAL_CALL;
            return flow.isComputed() ? symbol::RefType::COMPUTED_CALL : symbol::RefType::UNCONDITIONAL_CALL;
        }
        if (flow.isJump()) {
            if (flow.isTerminal()) return flow.isConditional()
                ? symbol::RefType::CONDITIONAL_TERMINATOR : symbol::RefType::JUMP_TERMINATOR;
            if (flow.isConditional()) return flow.isComputed()
                ? symbol::RefType::CONDITIONAL_COMPUTED_JUMP : symbol::RefType::CONDITIONAL_JUMP;
            return flow.isComputed() ? symbol::RefType::COMPUTED_JUMP : symbol::RefType::UNCONDITIONAL_JUMP;
        }
        if (flow.isTerminal()) return symbol::RefType::TERMINATOR;
        return symbol::RefType::FALL_THROUGH;
    }

    /// Determine whether a stored flow reference belongs to the original call/jump class being rewritten.
    /// @param original Decode's pre-override flow type.
    /// @param reference Existing stored reference type.
    /// @return True when the source mutates this edge for a changed call/jump/terminal category.
    static bool sameFlowClass(const symbol::FlowType& original, const symbol::RefType& reference) {
        return (original.isCall() && reference.isCall()) || (original.isJump() && reference.isJump()) ||
               (original.isTerminal() && reference.isTerminal());
    }

    /// Resolve a direct decoded flow target into the PE RAM space.
    /// @return Source target or null for a missing/indirect destination.
    address::AddressPtr decodedTarget() const {
        if (!decoded_.flow.target || decoded_.flow.kind == recode::core::FlowKind::indirect_branch ||
            decoded_.flow.kind == recode::core::FlowKind::indirect_call ||
            decoded_.flow.kind == recode::core::FlowKind::return_op) return nullptr;
        auto* ram = program_->getAddressFactory().getAddressSpace(decoded_.flow.target->space.name());
        if (!ram || !ram->isMemorySpace()) return nullptr;
        return ram->getAddress(std::bit_cast<std::int64_t>(decoded_.flow.target->offset));
    }

public:
    /// Attach one valid Sleigh instruction to a Program without mutating its Listing.
    /// @param program Owning Program that outlives this instruction.
    /// @param address PE RAM start address, which must match the decoded address.
    /// @param decoded Complete bounded decoder result.
    /// @param flowOverrideChanged Owning Program event callback; empty for unregistered diagnostic instances.
    InMemoryInstruction(Program& program, address::AddressPtr address,
                        recode::core::DecodedInstruction decoded,
                        std::function<void(Instruction&, const FlowOverride&, const FlowOverride&)> flowOverrideChanged = {})
        : program_(&program), address_(std::move(address)), decoded_(std::move(decoded)),
          decodedFlow_(&flowType(decoded_.flow)), flowOverrideChanged_(std::move(flowOverrideChanged)) {
        if (!address_ || decoded_.length == 0 || decoded_.length > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::invalid_argument("Instruction requires an address and a positive representable length");
        if (!address_->isMemoryAddress()) throw std::invalid_argument("Sleigh instruction must reside in PE memory");
        // Keep decoder p-code compact until an analyzer actually requests the richer source model objects.
    }

    /// Return the instruction's retained start address.
    /// @return Stable source address identity.
    address::AddressPtr getAddress() const override { return address_; }
    /// Return inclusive minimum.
    /// @return Same identity as `getAddress`.
    address::AddressPtr getMinAddress() const override { return address_; }
    /// Return inclusive last byte without wrapping across an address-space boundary.
    /// @return End address of the encoded instruction.
    address::AddressPtr getMaxAddress() const override { return address_->addNoWrap(getLength() - 1); }
    /// Return byte width from the decoder.
    /// @return Positive representable instruction length.
    int getLength() const override { return static_cast<int>(decoded_.length); }
    /// Read the retained raw Sleigh decode length; user length-override mutation is not supported here.
    /// @return Processor prototype's original byte extent.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Instruction.java (getParsedLength)
    int getParsedLength() const override { return static_cast<int>(decoded_.length); }
    /// Return owner.
    /// @return Program retaining this instruction's listing and reference graph.
    Program& getProgram() const override { return *program_; }
    /// Read all outgoing reference records.
    /// @return Manager insertion-order snapshot.
    std::vector<symbol::ReferencePtr> getReferencesFrom() const override {
        return program_->getReferenceManager().getReferencesFrom(address_);
    }
    /// Iterate references to this instruction start.
    /// @return Manager-owned incoming reference cursor.
    symbol::ReferenceIterator getReferenceIteratorTo() const override {
        return program_->getReferenceManager().getReferencesTo(address_);
    }
    /// Return assembly mnemonic.
    /// @return Exact Sleigh mnemonic without reformatting.
    std::string getMnemonicString() const override { return decoded_.mnemonic; }
    /// Test encoded-byte containment.
    /// @param addr Candidate address.
    /// @return True when it lies inclusively within this same-space instruction.
    bool contains(const address::AddressPtr& addr) const override {
        return addr && addr->hasSameAddressSpace(address_) && addr->compareTo(address_) >= 0 && addr->compareTo(getMaxAddress()) <= 0;
    }
    /// Return an explicit address operand when the decoder identifies one.
    /// @param opIndex Zero-based decoded operand.
    /// @return PE address for direct address-kind operand or null.
    address::AddressPtr getAddress(int opIndex) const override {
        if (opIndex < 0 || static_cast<std::size_t>(opIndex) >= decoded_.operands.size()) return nullptr;
        const auto& operand = decoded_.operands[static_cast<std::size_t>(opIndex)];
        if (operand.kind == recode::core::OperandKind::address && operand.value)
            return program_->getAddressFactory().getDefaultAddressSpace().getAddress(std::bit_cast<std::int64_t>(*operand.value));
        for (const auto& object : getOpObjects(opIndex)) {
            if (const auto* addressValue = std::get_if<address::AddressPtr>(&object)) return *addressValue;
            if (const auto* reg = std::get_if<lang::RegisterPtr>(&object)) return (*reg)->getAddress();
            if (const auto* scalarValue = std::get_if<scalar::Scalar>(&object))
                if (operand.kind == recode::core::OperandKind::address)
                    return program_->getAddressFactory().getDefaultAddressSpace().getAddress(scalarValue->getUnsignedValue());
        }
        return nullptr;
    }
    /// Read outgoing mnemonic-slot references.
    /// @return References in manager order filtered to `CodeUnit::MNEMONIC`.
    std::vector<symbol::ReferencePtr> getMnemonicReferences() const override {
        return program_->getReferenceManager().getReferencesFrom(address_, CodeUnit::MNEMONIC);
    }
    /// Read outgoing operand references.
    /// @param index Zero-based operand slot.
    /// @return Matching references in manager order.
    std::vector<symbol::ReferencePtr> getOperandReferences(int index) const override {
        return program_->getReferenceManager().getReferencesFrom(address_, index);
    }
    /// Return primary reference for one operand.
    /// @param index Operand slot or mnemonic sentinel.
    /// @return Manager-selected reference or null.
    symbol::ReferencePtr getPrimaryReference(int index) const override {
        return program_->getReferenceManager().getPrimaryReferenceFrom(address_, index);
    }
    /// Add mnemonic reference through the common graph semantics.
    /// @param refAddr Target. @param refType Exact source type. @param sourceType Provenance.
    void addMnemonicReference(const address::AddressPtr& refAddr, const symbol::RefType& refType,
                              const symbol::SourceType& sourceType) override {
        program_->getReferenceManager().addMemoryReference(address_, refAddr, refType, sourceType, CodeUnit::MNEMONIC);
    }
    /// Add operand reference through the common graph semantics.
    /// @param index Operand slot. @param refAddr Target. @param type Reference type. @param sourceType Provenance.
    void addOperandReference(int index, const address::AddressPtr& refAddr, const symbol::RefType& type,
                             const symbol::SourceType& sourceType) override {
        if (index < 0 || static_cast<std::size_t>(index) >= decoded_.operands.size())
            throw std::out_of_range("Instruction operand reference index is out of range");
        program_->getReferenceManager().addMemoryReference(address_, refAddr, type, sourceType, index);
    }
    /// Remove a mnemonic edge to one destination.
    /// @param refAddr Target address.
    void removeMnemonicReference(const address::AddressPtr& refAddr) override {
        if (auto reference = program_->getReferenceManager().getReference(address_, refAddr, CodeUnit::MNEMONIC))
            program_->getReferenceManager().deleteReference(reference);
    }
    /// Remove an operand edge to one destination.
    /// @param index Operand slot. @param refAddr Target address.
    void removeOperandReference(int index, const address::AddressPtr& refAddr) override {
        if (auto reference = program_->getReferenceManager().getReference(address_, refAddr, index))
            program_->getReferenceManager().deleteReference(reference);
    }
    /// Return effective flow type after original override mapping.
    /// @return Exact immutable FlowType singleton.
    const symbol::FlowType& getFlowType() const override {
        return FlowOverride::getModifiedFlowType(*decodedFlow_, *override_);
    }
    /// Return source flow override.
    /// @return Stable enum identity.
    FlowOverride getFlowOverride() const override { return *override_; }
    /// Set flow override while preserving its identity-sensitive enum value.
    /// @param flowOverride New source enum value.
    void setFlowOverride(const FlowOverride& flowOverride) override {
        const auto& nextOverride = FlowOverride::getFlowOverride(flowOverride.ordinal());
        if (override_ == &nextOverride) return;
        const auto previousOverride = *override_;
        const auto& originalFlow = getFlowType();
        override_ = &nextOverride;
        const auto& revisedFlow = getFlowType();
        for (const auto& reference : program_->getReferenceManager().getFlowReferencesFrom(address_)) {
            if (!sameFlowClass(originalFlow, reference->getReferenceType())) continue;
            const auto& revisedType = referenceType(revisedFlow);
            if (!revisedType.isFlow() || &reference->getReferenceType() == &revisedType) continue;
            const bool wasPrimary = reference->isPrimary();
            auto from = reference->getFromAddress();
            auto to = reference->getToAddress();
            auto source = reference->getSource();
            const auto operand = reference->getOperandIndex();
            program_->getReferenceManager().deleteReference(reference);
            auto replacement = program_->getReferenceManager().addMemoryReference(from, to, revisedType, source, operand);
            if (wasPrimary) program_->getReferenceManager().setPrimary(replacement, true);
        }
        if (flowOverrideChanged_) flowOverrideChanged_(*this, previousOverride, nextOverride);
    }
    /// Return effective fallthrough destination.
    /// @return Explicit override target, default next byte, or null when disabled.
    address::AddressPtr getFallThrough() const override {
        if (fallThroughOverrideSet_) return fallThroughOverride_;
        for (const auto& reference : program_->getReferenceManager().getReferencesFrom(address_))
            if (reference->getReferenceType().isFallthrough()) return reference->getToAddress();
        return hasFallthrough() ? getDefaultFallThrough() : nullptr;
    }
    /// Read source default fallthrough from effective flow type, not the next physical byte.
    /// @return Null after a terminating instruction or address overflow.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/InstructionDB.java (getDefaultFallThrough)
    address::AddressPtr getDefaultFallThrough() const override {
        if (!getFlowType().hasFallthrough()) return nullptr;
        try { return address_->addNoWrap(getDefaultFallThroughOffset()); }
        catch (const address::AddressOverflowException&) { return nullptr; }
    }
    /// Return source sequential fallthrough displacement.
    /// @return Encoded instruction length in bytes.
    std::int64_t getDefaultFallThroughOffset() const override { return getLength(); }
    /// Find previous instruction only when it actually flows here.
    /// @return Previous source instruction start or null.
    address::AddressPtr getFallFrom() const override {
        auto prior = program_->getListing().getInstructionBefore(address_);
        return prior && prior->getFallThrough() && prior->getFallThrough()->equals(address_) ? prior->getAddress() : nullptr;
    }
    /// Read effective reference-manager flow destinations in source HashSet traversal order.
    /// @return Unique non-indirect targets; one-target RETURN overrides expose no destinations.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/InstructionDB.java (getFlows)
    std::vector<address::AddressPtr> getFlows() const override {
        ghidra::util::datastruct::JavaHashSet<address::AddressPtr> result;
        for (const auto& reference : program_->getReferenceManager().getFlowReferencesFrom(address_)) {
            if (!reference->getReferenceType().isIndirect()) result.add(reference->getToAddress());
        }
        if (override_ == &FlowOverride::RETURN && result.size() == 1) return {};
        std::vector<address::AddressPtr> ordered;
        auto iterator = result.iterator();
        while (iterator.hasNext()) ordered.push_back(iterator.next());
        return ordered;
    }
    /// Read prototype targets independently of later reference creation.
    /// @return Direct memory target, absent for indirect/return flows or a RETURN override.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/InstructionDB.java (getDefaultFlows)
    std::vector<address::AddressPtr> getDefaultFlows() const override {
        if (override_ == &FlowOverride::RETURN) return {};
        if (auto target = decodedTarget()) return {target};
        return {};
    }
    /// x86 has no architectural delay slots.
    /// @return Zero.
    int getDelaySlotDepth() const override { return 0; }
    /// Test delay-slot membership.
    /// @return False for x86.
    bool isInDelaySlot() const override { return false; }
    /// Return decoder operand count.
    /// @return Number of source slots.
    int getNumOperands() const override { return static_cast<int>(decoded_.operands.size()); }
    /// Convert Sleigh's heterogeneous operand object list into source Scalar/Address/Register identities.
    /// @param opIndex Zero-based operand index.
    /// @return Ordered source objects; an unresolvable explicit register/address fails instead of fabricating nulls.
    std::vector<OperandObject> getOpObjects(int opIndex) const override {
        if (opIndex < 0 || static_cast<std::size_t>(opIndex) >= decoded_.operands.size()) return {};
        const auto& operand = decoded_.operands[static_cast<std::size_t>(opIndex)];
        std::vector<OperandObject> result;
        result.reserve(operand.objects.size() + 1);
        std::vector<lang::RegisterPtr> operandRegisters;
        std::string token;
        const auto collectRegister = [&](std::string_view name) {
            if (name.empty()) return;
            if (auto reg = program_->getLanguage().getRegister(name))
                if (std::ranges::none_of(operandRegisters, [&](const auto& existing) { return existing == reg; }))
                    operandRegisters.push_back(std::move(reg));
        };
        // Core preserves processor syntax rather than binding a model Register object; resolve standalone register
        // tokens through the exact SLA name map while keeping decoded OperandObject order.
        for (const unsigned char character : operand.text) {
            if (std::isalnum(character) || character == '_') token.push_back(static_cast<char>(character));
            else { collectRegister(token); token.clear(); }
        }
        collectRegister(token);
        std::size_t registerIndex = 0;
        const auto operandWidth = static_cast<int>(std::clamp<std::size_t>(
            operand.value_mask.empty() ? 8 : operand.value_mask.size(), 1, 8) * 8);
        for (const auto& object : operand.objects) {
            switch (object.kind) {
            case recode::core::OperandObject::Kind::scalar: {
                if (object.address_scalar) {
                    result.emplace_back(program_->getAddressFactory().getDefaultAddressSpace().getAddress(object.value));
                } else {
                    result.emplace_back(scalar::Scalar(operandWidth, object.value, true));
                }
                break;
            }
            case recode::core::OperandObject::Kind::address:
                result.emplace_back(program_->getAddressFactory().getDefaultAddressSpace().getAddress(object.value));
                break;
            case recode::core::OperandObject::Kind::register_value:
                if (registerIndex >= operandRegisters.size())
                    throw std::logic_error("Sleigh register operand text has no resolvable SLA register token: " + operand.text);
                result.emplace_back(operandRegisters[registerIndex++]);
                break;
            }
        }
        if (!result.empty()) return result;
        if (operand.kind == recode::core::OperandKind::register_value) {
            if (operandRegisters.empty()) throw std::logic_error("Sleigh register operand text has no resolvable SLA register token: " + operand.text);
            result.emplace_back(operandRegisters.front());
        } else if (operand.kind == recode::core::OperandKind::address && operand.value) {
            result.emplace_back(program_->getAddressFactory().getDefaultAddressSpace().getAddress(std::bit_cast<std::int64_t>(*operand.value)));
        } else if (operand.value) {
            result.emplace_back(scalar::Scalar(operandWidth, std::bit_cast<std::int64_t>(*operand.value), true));
        }
        return result;
    }
    /// Set/remove explicit fallthrough target.
    /// @param address Target or null to explicitly suppress default fallthrough.
    void setFallThrough(const address::AddressPtr& address) override {
        if (address && address->equals(getDefaultFallThrough())) {
            for (const auto& reference : program_->getReferenceManager().getReferencesFrom(address_))
                if (reference->getReferenceType().isFallthrough()) program_->getReferenceManager().deleteReference(reference);
            fallThroughOverrideSet_ = false;
            fallThroughOverride_.reset();
            return;
        }
        for (const auto& reference : program_->getReferenceManager().getReferencesFrom(address_))
            if (reference->getReferenceType().isFallthrough()) program_->getReferenceManager().deleteReference(reference);
        fallThroughOverrideSet_ = true;
        fallThroughOverride_ = address;
        if (address) program_->getReferenceManager().addMemoryReference(address_, address,
            symbol::RefType::FALL_THROUGH, symbol::SourceType::USER_DEFINED, CodeUnit::MNEMONIC);
    }
    /// Lazily materialize the original ordered p-code sequence and release its compact decoder form.
    /// @return A vector copy whose shared operations keep stable identities and Sleigh sequence order.
    /// @throws std::logic_error If Sleigh emitted a storage space absent from the owning Program.
    /// @throws std::out_of_range If a Sleigh varnode width cannot be represented by the source model.
    /// @throws std::bad_alloc If the operation graph cannot be allocated; a later call may retry conversion.
    /// @post The first successful call caches source-facing operations and releases duplicate decoder p-code.
    std::vector<pcode::PcodeOpPtr> getPcode() const override {
        std::call_once(pcodeOnce_, [this] {
            std::vector<pcode::PcodeOpPtr> converted;
            converted.reserve(decoded_.pcode.size());
            for (std::size_t index = 0; index < decoded_.pcode.size(); ++index) {
                const auto& operation = decoded_.pcode[index];
                std::vector<pcode::VarnodePtr> inputs;
                inputs.reserve(operation.inputs.size());
                for (const auto& input : operation.inputs) inputs.push_back(varnode(input));
                auto output = operation.output ? varnode(*operation.output) : nullptr;
                converted.push_back(std::make_shared<pcode::PcodeOp>(address_, static_cast<std::int32_t>(index),
                    static_cast<std::int32_t>(operation.opcode), std::move(inputs), std::move(output)));
            }
            // Build off to the side so an allocation failure leaves the retryable cache and source payload intact.
            pcode_.swap(converted);
            std::vector<recode::core::PcodeOp>().swap(decoded_.pcode);
        });
        return pcode_;
    }
    /// Query source effective fallthrough state.
    /// @return Explicit override presence or flow-type behavior.
    bool hasFallthrough() const override {
        if (fallThroughOverrideSet_) return static_cast<bool>(fallThroughOverride_);
        for (const auto& reference : program_->getReferenceManager().getReferencesFrom(address_))
            if (reference->getReferenceType().isFallthrough()) return true;
        return getFlowType().hasFallthrough();
    }
};

} // namespace ghidra::program::model::listing
