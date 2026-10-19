// Module purpose: preserve the explicit reference command boundary used by
// disassembly and analyzer mutations. Reference identity, replacement, and event
// delivery remain the ReferenceManager's responsibility rather than command-local state.
export module analyzers_new.AddReferenceCmd;
import std;
import analyzers_new.model;
import analyzers_new.command;
import analyzers_new.reference_types;
import analyzers_new.SourceType;

export namespace ghidra::app::cmd::refs {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::symbol;
using namespace ghidra::program::model::listing;
using ghidra::framework::cmd::Command;

/// Add a memory reference while preserving source type, provenance and operand index.
class AddReferenceCmd final : public Command<Program> {
    /// Source location and destination retained for command application.
    AddressPtr from_;
    AddressPtr to_;
    /// Original reference kind and provenance are stable singleton/value identities.
    RefType const* type_;
    SourceType const* source_;
    std::int32_t operandIndex_;
    std::optional<std::string> status_;
public:
    /// Construct a command for one memory reference.
    /// @param from Source code-unit address.
    /// @param to Destination address.
    /// @param type Source reference kind.
    /// @param source Reference provenance.
    /// @param operandIndex Operand index, or the original MNEMONIC sentinel.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java (addMemoryReference command adaptation)
    AddReferenceCmd(AddressPtr from, AddressPtr to, RefType const& type, SourceType const& source,
        std::int32_t operandIndex = 0)
        : from_(std::move(from)), to_(std::move(to)), type_(std::addressof(type)),
          source_(std::addressof(source)), operandIndex_(operandIndex) {}

    /// Apply the reference through Program's manager and preserve failure diagnostics.
    /// @param program Program whose reference graph owns the new edge.
    /// @return True after the manager accepts the edge; false for invalid input addresses.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java (addMemoryReference)
    bool applyTo(Program& program) override {
        if (!from_ || !to_) {
            status_ = "A reference requires both a source and destination address";
            return false;
        }
        try {
            program.getReferenceManager().addMemoryReference(from_, to_, *type_, *source_, operandIndex_);
            status_.reset();
            return true;
        }
        catch (std::exception const& error) {
            status_ = error.what();
            return false;
        }
    }

    /// Return the last rejected-reference diagnostic.
    /// @return Null after successful application, otherwise explanatory failure text.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/Command.java
    std::optional<std::string> getStatusMsg() const override { return status_; }

    /// Return the original command's lifecycle label.
    /// @return Stable command name.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/cmd/Command.java
    std::string getName() const override { return "Add Reference"; }
};
}
