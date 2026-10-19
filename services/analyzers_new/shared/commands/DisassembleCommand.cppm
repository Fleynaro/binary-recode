// Module purpose: preserve the analyzer-facing disassembly command lifecycle.
// The command owns the requested address bounds and asks the Sleigh-backed
// Disassembler to perform real decode/listing/reference mutations under a monitor.
export module analyzers_new.DisassembleCommand;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.command;
import analyzers_new.Disassembler;

export namespace ghidra::app::cmd::disassemble {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::lang;
using namespace ghidra::program::model::listing;
using ghidra::util::task::TaskMonitor;
using ghidra::framework::cmd::BackgroundCommand;

/// Background command that decodes requested undefined code units into a Program.
class DisassembleCommand final : public BackgroundCommand<Program> {
    /// Owned start and optional hard restriction sets outlive synchronous execution.
    AddressSet starts_;
    std::optional<AddressSet> restricted_;
    /// Base-register seed applied at each requested disassembly range start.
    RegisterValuePtr initialContext_;
    bool followFlow_;
    AddressSet result_;

public:
    /// Construct the analyzer scheduler's bulk-disassembly command.
    /// @param startSet Candidate inclusive address ranges.
    /// @param restrictedSet Optional inclusive bounds for decoded bytes and flow.
    /// @param followFlow Whether control-flow references are recursively decoded.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/DisassembleCommand.java
    DisassembleCommand(AddressSetView const& startSet, AddressSetView const* restrictedSet = nullptr,
        bool followFlow = true)
        : BackgroundCommand<Program>("Disassemble", true, true, false),
          starts_(startSet), followFlow_(followFlow) {
        if (restrictedSet) {
            restricted_.emplace(*restrictedSet);
        }
    }

    /// Construct a command for one seed address.
    /// @param startAddress Address from which linear/flow decoding begins.
    /// @param restrictedSet Optional inclusive bounds for decoded bytes and flow.
    /// @param followFlow Whether control-flow references are recursively decoded.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/DisassembleCommand.java
    explicit DisassembleCommand(AddressPtr startAddress, AddressSetView const* restrictedSet = nullptr,
        bool followFlow = true)
        : BackgroundCommand<Program>("Disassemble", true, true, false),
          starts_(startAddress), followFlow_(followFlow) {
        if (restrictedSet) {
            restricted_.emplace(*restrictedSet);
        }
    }

    /// Normalize and retain a source register context for the disassembly seeds.
    /// @param initialContext Register value or null to clear the seed.
    /// @post Nonnull subregister values are widened to their base register, matching Ghidra precedence.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/DisassembleCommand.java
    void setInitialContext(RegisterValuePtr initialContext) {
        if (initialContext) {
            auto reg = initialContext->getRegister();
            auto base = reg ? reg->getBaseRegister() : nullptr;
            if (base) {
                initialContext = initialContext->getRegisterValue(base);
            }
        }
        initialContext_ = std::move(initialContext);
    }

    /// Execute the actual decoder and report its installed instruction address set.
    /// @param program Program owning the concrete decoder and listing.
    /// @param monitor Progress/cancellation monitor.
    /// @return True when command execution completed without cancellation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/DisassembleCommand.java
    bool applyTo(Program& program, TaskMonitor& monitor) override {
        auto disassembler = ghidra::program::disassemble::Disassembler::getDisassembler(program, monitor);
        result_ = disassembler->disassemble(starts_, restricted_ ? std::addressof(*restricted_) : nullptr,
            initialContext_, followFlow_);
        return !monitor.isCancelled();
    }

    /// Return all addresses installed by the most recent execution.
    /// @return Owned instruction-byte ranges from the concrete decoder run.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/DisassembleCommand.java
    const AddressSet& getDisassembledAddressSet() const { return result_; }

    /// Return the stable command lifecycle label.
    /// @return Source command name.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/DisassembleCommand.java
    std::string getName() const override { return "Disassemble"; }
};
}
