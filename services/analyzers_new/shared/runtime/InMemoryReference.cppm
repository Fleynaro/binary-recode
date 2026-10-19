// Module purpose: provide one mutable in-memory reference entity for the NEW analyzer runtime.
// The entity retains Java's value-based address key, exact provenance and operand attachment while allowing manager
// mutations to replace type/primary/association metadata without losing its stable shared identity.
export module analyzers_new.runtime:InMemoryReference;
import std;
import analyzers_new.model;

export namespace ghidra::program::model::symbol {

/// Process-local reference record retaining source address, destination, operand, and manager mutation state.
class InMemoryReference final : public Reference {
    /// Address where the reference originates; shared identity is retained independently from value equality.
    address::AddressPtr from_;
    /// Referenced destination address retained independently from its value key.
    address::AddressPtr to_;
    /// Exact source singleton describing flow/data classification.
    const RefType* type_;
    /// Retained source provenance value; native caller temporaries must not dangle after mutation.
    SourceType source_;
    /// Java operand key, with MNEMONIC reserved for instruction-level attachments.
    int operandIndex_;
    /// Primary flag unique among references from one source and operand.
    bool primary_;
    /// Optional label association ID, or -1 when no symbol is associated.
    std::int64_t symbolID_;
    /// Distinguishes offset references from ordinary references.
    bool offsetReference_;
    /// Distinguishes shifted references from ordinary references.
    bool shiftedReference_;
    /// Signed offset or shifted-reference amount preserved by the source subtype.
    std::int64_t offsetOrShift_;

public:
    /// Create a valid source reference value before it is adopted by a manager.
    /// @param from Source memory address or source external-entry sentinel.
    /// @param to Destination address retained even when a manager key compares equal to another object.
    /// @param type Exact immutable source reference/flow type.
    /// @param source Exact immutable source-markup provenance.
    /// @param operandIndex Nonnegative operand or `REFERENCE_MNEMONIC`.
    /// @param primary Initial primary state; the manager enforces per-operand exclusivity.
    /// @param symbolID Associated symbol identity or -1.
    /// @param isOffset Whether the value carries offset-reference semantics.
    /// @param isShifted Whether the value carries shifted-reference semantics.
    /// @param offsetOrShift Signed displacement or shift count for its subtype.
    InMemoryReference(address::AddressPtr from, address::AddressPtr to, const RefType& type,
                      const SourceType& source, int operandIndex, bool primary = false,
                      std::int64_t symbolID = -1, bool isOffset = false,
                      bool isShifted = false, std::int64_t offsetOrShift = 0)
        : from_(std::move(from)), to_(std::move(to)), type_(&type), source_(source),
          operandIndex_(operandIndex), primary_(primary), symbolID_(symbolID),
          offsetReference_(isOffset), shiftedReference_(isShifted), offsetOrShift_(offsetOrShift) {
        if (!from_ || !to_) throw std::invalid_argument("Reference requires non-null from and to addresses");
        if (operandIndex_ < REFERENCE_MNEMONIC) throw std::invalid_argument("Reference operand index is below MNEMONIC");
        if (offsetReference_ && shiftedReference_) throw std::invalid_argument("Reference cannot be both offset and shifted");
    }

    /// Return the source address object without reconstructing an equal-valued address.
    /// @return Retained origin address.
    address::AddressPtr getFromAddress() const override { return from_; }
    /// Return the destination address object without reconstructing an equal-valued address.
    /// @return Retained target address.
    address::AddressPtr getToAddress() const override { return to_; }
    /// Return the immutable reference-type singleton.
    /// @return Exact stored type identity.
    const RefType& getReferenceType() const override { return *type_; }
    /// Return the exact provenance singleton.
    /// @return Exact stored source identity.
    const SourceType& getSource() const override { return source_; }
    /// Return the source operand attachment.
    /// @return Operand number or `REFERENCE_MNEMONIC`.
    int getOperandIndex() const override { return operandIndex_; }
    /// Return the optional symbol association.
    /// @return Associated ID, or -1 when unassociated.
    std::int64_t getSymbolID() const override { return symbolID_; }
    /// Return current manager-selected primary state.
    /// @return True only when selected as primary for this source operand.
    bool isPrimary() const override { return primary_; }
    /// Classify memory references by destination space using the original model predicate.
    /// @return True when the destination belongs to a memory address space.
    bool isMemoryReference() const override { return to_->isMemoryAddress(); }
    /// Classify external references by destination space.
    /// @return True when the destination belongs to EXTERNAL space.
    bool isExternalReference() const override { return to_->isExternalAddress(); }
    /// Classify stack references by destination space.
    /// @return True when the destination belongs to STACK space.
    bool isStackReference() const override { return to_->isStackAddress(); }
    /// Classify register references by destination space.
    /// @return True when the destination belongs to REGISTER space.
    bool isRegisterReference() const override { return to_->isRegisterAddress(); }
    /// Report retained offset subtype state.
    /// @return True for an offset-reference record.
    bool isOffsetReference() const override { return offsetReference_; }
    /// Report retained shifted subtype state.
    /// @return True for a shifted-reference record.
    bool isShiftedReference() const override { return shiftedReference_; }
    /// Recognize the source external-entry marker.
    /// @return True only for `RefType::EXTERNAL_REF` attached to the mnemonic slot from NO_ADDRESS.
    bool isEntryPointReference() const override {
        return from_ == address::Address::NO_ADDRESS && operandIndex_ == REFERENCE_MNEMONIC &&
               type_ == &RefType::EXTERNAL_REF;
    }
    /// Classify mnemonic attachment by the Java negative-index rule.
    /// @return True for any negative source operand attachment.
    bool isMnemonicReference() const override { return operandIndex_ < 0; }
    /// Classify a concrete processor operand attachment.
    /// @return True for a nonnegative operand index.
    bool isOperandReference() const override { return operandIndex_ >= 0; }
    /// Compare using Java reference ordering: from address, operand index, then destination.
    /// @param reference Other reference value.
    /// @return Negative, zero, or positive according to source ordering.
    int compareTo(const Reference& reference) const override {
        auto order = from_->compareTo(*reference.getFromAddress());
        if (order != 0) return order;
        if (operandIndex_ != reference.getOperandIndex()) return operandIndex_ < reference.getOperandIndex() ? -1 : 1;
        return to_->compareTo(*reference.getToAddress());
    }
    /// Compare stable graph-key and source metadata values.
    /// @param reference Candidate source reference.
    /// @return True when addresses, operand, type, source, and subtype payload match.
    bool equals(const Reference& reference) const override {
        const auto* other = dynamic_cast<const InMemoryReference*>(&reference);
        return other && from_->equals(*other->from_) && to_->equals(*other->to_) &&
               type_ == other->type_ && source_ == other->source_ && operandIndex_ == other->operandIndex_ &&
               offsetReference_ == other->offsetReference_ && shiftedReference_ == other->shiftedReference_ &&
               offsetOrShift_ == other->offsetOrShift_;
    }
    /// Produce a deterministic Java-style hash over the graph key.
    /// @return Signed 32-bit hash bits.
    std::int32_t hashCode() const override {
        auto value = std::uint32_t(from_->hashCode());
        value = value * 31U + std::uint32_t(to_->hashCode());
        value = value * 31U + std::uint32_t(operandIndex_);
        return std::bit_cast<std::int32_t>(value);
    }
    /// Render the reference without exposing storage-specific IDs.
    /// @return Source-oriented from/to/type/source/operand description.
    std::string toString() const override {
        return from_->toString() + " -> " + to_->toString() + " (" +
               std::string(type_->toString()) + ", " + std::string(source_.getDisplayString()) +
               ", operand " + std::to_string(operandIndex_) + ")";
    }

    /// Read the subtype payload for manager reconstruction and tests.
    /// @return Offset or shift payload.
    std::int64_t getOffsetOrShift() const { return offsetOrShift_; }
    /// Replace type in place so every retained shared reference observes the manager update.
    /// @param type New exact source type singleton.
    void setReferenceType(const RefType& type) { type_ = &type; }
    /// Set primary state as part of manager-enforced exclusivity.
    /// @param primary New primary state.
    void setPrimaryState(bool primary) { primary_ = primary; }
    /// Set explicit symbol association after the manager validates the symbol.
    /// @param symbolID Symbol ID or -1 to remove an association.
    void setSymbolID(std::int64_t symbolID) { symbolID_ = symbolID; }
};

} // namespace ghidra::program::model::symbol
