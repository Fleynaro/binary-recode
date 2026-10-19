// Module purpose: preserve CreateDataCmd as a synchronous, typed command boundary.
// It translates UI/source force flags to DataUtilities policies and leaves every
// real definition and overlap decision to the Program's Listing implementation.
export module analyzers_new.CreateDataCmd;
import std;
import analyzers_new.model;
import analyzers_new.command;
import analyzers_new.DataUtilities;

export namespace ghidra::app::cmd::data {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::listing;
using ghidra::framework::cmd::Command;
using ClearDataMode = DataUtilities::ClearDataMode;

/// Command that defines a data type at one address with source-compatible clearing.
class CreateDataCmd final : public Command<Program> {
    /// Data start and resolved type are borrowed identities owned by the caller/manager.
    AddressPtr address_;
    DataTypePtr dataType_;
    /// Pointer stacking and data clearing are independent source policy switches.
    bool stackPointers_ = false;
    ClearDataMode clearMode_ = ClearDataMode::CLEAR_ALL_UNDEFINED_CONFLICT_DATA;
    /// Command identity remains stable for scheduler/logging integrations.
    std::string name_;
    std::optional<std::string> status_;
public:
    /// Construct the common data-definition command used by pointer/table analyzers.
    /// @param address Address receiving the type.
    /// @param dataType Type identity to define.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateDataCmd.java
    CreateDataCmd(AddressPtr address, DataTypePtr dataType)
        : address_(std::move(address)), dataType_(std::move(dataType)),
          name_(dataType_ ? "Create " + dataType_->getDisplayName() : "Create data") {}

    /// Construct an explicit source clearing-policy variant.
    /// @param address Data start.
    /// @param dataType Type identity.
    /// @param stackPointers Whether source pointer nesting is requested.
    /// @param clearMode Permitted conflicting-data removal policy.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateDataCmd.java
    CreateDataCmd(AddressPtr address, DataTypePtr dataType, bool stackPointers, ClearDataMode clearMode)
        : address_(std::move(address)), dataType_(std::move(dataType)), stackPointers_(stackPointers),
          clearMode_(clearMode), name_(dataType_ ? "Create " + dataType_->getDisplayName() : "Create data") {}

    /// Translate a force request into the original all-conflict or undefined-only policy.
    /// @param address Data start.
    /// @param force Whether any conflicting data may be cleared.
    /// @param dataType Type identity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateDataCmd.java
    CreateDataCmd(AddressPtr address, bool force, DataTypePtr dataType)
        : CreateDataCmd(std::move(address), std::move(dataType), false,
              force ? ClearDataMode::CLEAR_ALL_CONFLICT_DATA : ClearDataMode::CLEAR_ALL_UNDEFINED_CONFLICT_DATA) {}

    /// Execute DataUtilities and retain its diagnostic on a rejected insertion.
    /// @param program Program whose Listing receives the actual data mutation.
    /// @return True when the requested type is created or already equivalent.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateDataCmd.java
    bool applyTo(Program& program) override {
        try {
            DataUtilities::createData(program, address_, dataType_, -1, stackPointers_, clearMode_);
            status_.reset();
            return true;
        }
        catch (std::exception const& error) {
            status_ = error.what();
            return false;
        }
    }

    /// Return the last command failure text.
    /// @return Null after success or the insertion diagnostic after failure.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateDataCmd.java
    std::optional<std::string> getStatusMsg() const override { return status_; }

    /// Return the display name captured from the requested type at construction.
    /// @return Stable command title.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateDataCmd.java
    std::string getName() const override { return name_; }
};
}
