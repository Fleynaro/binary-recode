// Module purpose: implement Ghidra's label command over the source SymbolTable
// contract. It retains namespace selection, source priority, editable label state,
// created-symbol identity and command diagnostics used by AddressTable.
export module analyzers_new.AddLabelCmd;
import std;
import analyzers_new.model;
import analyzers_new.command;
import analyzers_new.SourceType;
export import analyzers_new.task;

export namespace ghidra::app::cmd::label {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::symbol;
using ghidra::util::exception::InvalidInputException;
using ghidra::framework::cmd::Command;

/// Add one source label through Program's symbol table and retain the created identity.
class AddLabelCmd final : public Command<Program> {
    /// Address and mutable label text mirror the original command's setter contract.
    AddressPtr address_;
    std::string name_;
    /// Explicit namespace takes precedence; local selection resolves the current function/symbol scope.
    NamespacePtr namespace_;
    bool useLocalNamespace_ = false;
    /// Source provenance determines symbol priority when names collide.
    SourceType source_;
    std::optional<std::string> error_;
    SymbolPtr symbol_;

public:
    /// Construct a command with an explicit namespace identity.
    /// @param address Address receiving the label.
    /// @param name Label text; an empty value requests an address-derived source label.
    /// @param namespaceValue Explicit namespace or null for global scope.
    /// @param source Symbol provenance and priority.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    AddLabelCmd(AddressPtr address, std::string name, NamespacePtr namespaceValue, SourceType source)
        : address_(std::move(address)), name_(std::move(name)), namespace_(std::move(namespaceValue)),
          source_(source) {}

    /// Construct a command that optionally resolves the label's local namespace.
    /// @param address Address receiving the label.
    /// @param name Label text; an empty value requests an address-derived source label.
    /// @param useLocalNamespace Whether to use the containing function/primary symbol scope.
    /// @param source Symbol provenance and priority.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    AddLabelCmd(AddressPtr address, std::string name, bool useLocalNamespace, SourceType source)
        : address_(std::move(address)), name_(std::move(name)),
          useLocalNamespace_(useLocalNamespace), source_(source) {}

    /// Construct a command in the global namespace.
    /// @param address Address receiving the label.
    /// @param name Label text; an empty value requests an address-derived source label.
    /// @param source Symbol provenance and priority.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    AddLabelCmd(AddressPtr address, std::string name, SourceType source)
        : AddLabelCmd(std::move(address), std::move(name), NamespacePtr{}, source) {}

    /// Create the label and preserve source namespace and invalid-name outcomes.
    /// @param program Program whose SymbolTable owns symbol identity and events.
    /// @return True when SymbolTable accepts and returns the label.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    bool applyTo(Program& program) override {
        symbol_.reset();
        error_.reset();
        if (!address_) {
            error_ = "A label requires an address";
            return false;
        }
        if (useLocalNamespace_ && !namespace_) {
            auto function = program.getFunctionManager().getFunctionContaining(address_);
            if (function) {
                auto functionSymbol = function->getSymbol();
                namespace_ = functionSymbol ? functionSymbol->getParentNamespace() : nullptr;
            }
            else {
                auto primary = program.getSymbolTable().getPrimarySymbol(address_);
                namespace_ = primary ? primary->getParentNamespace() : nullptr;
            }
        }
        auto actualName = name_;
        if (actualName.empty()) {
            // The current SymbolTable contract requires text; encode only the offset to keep the fallback valid.
            std::array<char, 16> offsetText{};
            auto const offset = static_cast<std::uint64_t>(address_->getOffset());
            auto const converted = std::to_chars(offsetText.data(), offsetText.data() + offsetText.size(), offset, 16);
            if (converted.ec != std::errc{}) {
                error_ = "Could not format a default label for this address";
                return false;
            }
            actualName = "LAB_" + std::string(offsetText.data(), converted.ptr);
        }
        try {
            symbol_ = program.getSymbolTable().createLabel(address_, actualName, namespace_, source_);
            if (!symbol_) {
                error_ = "Symbol table did not create the requested label";
                return false;
            }
            return true;
        }
        catch (InvalidInputException const& error) {
            error_ = name_.empty() ? "You must enter a valid label name" :
                "Invalid name: " + std::string(error.what());
            return false;
        }
    }

    /// Return the most recent command diagnostic.
    /// @return Null after success or an English naming/creation error.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    std::optional<std::string> getStatusMsg() const override { return error_; }

    /// Return the command lifecycle label.
    /// @return Stable source command name.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    std::string getName() const override { return "Add Label"; }

    /// Read the mutable requested label text.
    /// @return Current label name, including empty when default naming was requested.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    const std::string& getLabelName() const { return name_; }

    /// Read the mutable requested address.
    /// @return Current label address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    AddressPtr getLabelAddr() const { return address_; }

    /// Change the label destination before command application.
    /// @param address Replacement label address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    void setLabelAddr(AddressPtr address) { address_ = std::move(address); }

    /// Change label text before command application.
    /// @param name Replacement source symbol name.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    void setLabelName(std::string name) { name_ = std::move(name); }

    /// Change explicit namespace before command application.
    /// @param namespaceValue Namespace identity or null for global resolution.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    void setNamespace(NamespacePtr namespaceValue) { namespace_ = std::move(namespaceValue); }

    /// Return the created symbol identity after successful application.
    /// @return Symbol manager object, or null before success.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/label/AddLabelCmd.java
    SymbolPtr getSymbol() const { return symbol_; }
};
}
