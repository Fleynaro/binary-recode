/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve referenced-string datatype selection and clear-policy
// mutation through DataUtilities. This command owns status only; Listing owns
// actual data extents, overlap checks and event propagation.
export module analyzers_new.CreateStringCmd;
import std;
import analyzers_new.model;
import analyzers_new.command;
import analyzers_new.StringDataTypes;
import analyzers_new.DataUtilities;
import analyzers_new.CodeUnitInsertionException;
export namespace ghidra::app::cmd::data {
using namespace ghidra::program::model::data;
using ghidra::program::model::address::AddressPtr;
using ghidra::program::model::listing::Program;
/// Retains source string type/address/clear-mode state until one Listing mutation.
class CreateStringCmd final : public ghidra::framework::cmd::Command<Program> {
    /// Retained source start identity.
    AddressPtr address_;
    /// Source datatype selection; fixed versus terminated types remain distinct.
    DataTypePtr type_;
    /// Requested byte length; -1 requests type-derived terminated length.
    int length_;
    /// Original conflict-removal policy.
    DataUtilities::ClearDataMode mode_;
    /// Nullable source insertion diagnostic.
    std::optional<std::string> message_;
    /// Select the original Unicode/fixed-ASCII/terminated-ASCII datatype.
    /// @param unicode True for UTF-16LE source datatype. @param length Requested byte extent.
    /// @return Newly retained source datatype identity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateStringCmd.java (getStringDataType)
    static DataTypePtr getStringDataType(bool unicode, int length) {
        if (unicode) return std::make_shared<UnicodeDataType>();
        if (length > 0) return std::make_shared<StringDataType>();
        return std::make_shared<TerminatedStringDataType>();
    }
public:
    /// Bind a concrete source datatype and requested clear policy.
    /// @param address Non-null start. @param type Retained string type. @param length Byte limit.
    /// @param mode Source clear policy used by Listing insertion.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateStringCmd.java (<init>(Address,AbstractStringDataType,int,ClearDataMode))
    CreateStringCmd(AddressPtr address, DataTypePtr type, int length, DataUtilities::ClearDataMode mode)
        : address_(std::move(address)), type_(std::move(type)), length_(length), mode_(mode) {}
    /// Select source width and explicit conflict policy.
    /// @param address Start. @param length Byte length. @param unicode UTF-16 selection. @param mode Clear policy.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateStringCmd.java (<init>(Address,int,boolean,ClearDataMode))
    CreateStringCmd(AddressPtr address, int length, bool unicode, DataUtilities::ClearDataMode mode)
        : CreateStringCmd(std::move(address), getStringDataType(unicode, length), length, mode) {}
    /// Create fixed length ASCII/Unicode with the source single-data clear policy.
    /// @param address Start. @param length Byte length. @param unicode UTF-16 selection.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateStringCmd.java (<init>(Address,int,boolean))
    CreateStringCmd(AddressPtr address, int length, bool unicode)
        : CreateStringCmd(std::move(address), length, unicode, DataUtilities::ClearDataMode::CLEAR_SINGLE_DATA) {}
    /// Request a terminated ASCII type-derived length.
    /// @param address Candidate start.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateStringCmd.java (<init>(Address))
    explicit CreateStringCmd(AddressPtr address) : CreateStringCmd(std::move(address), -1, false) {}
    /// Request fixed length ASCII.
    /// @param address Candidate start. @param length Byte extent.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateStringCmd.java (<init>(Address,int))
    CreateStringCmd(AddressPtr address, int length) : CreateStringCmd(std::move(address), length, false) {}
    /// Create the actual source data and retain only checked insertion failures as command status.
    /// @param program Mutable target. @return False on CodeUnitInsertionException; other failures propagate.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateStringCmd.java (applyTo)
    bool applyTo(Program& program) override {
        try {
            int length = length_;
            if (length <= 0) {
                // Dynamic strings are bounded by their containing block, never by a fabricated default length.
                const auto block = program.getMemory().getBlock(address_);
                const auto stringType = std::dynamic_pointer_cast<AbstractStringDataType>(type_);
                if (!block || !stringType) throw ghidra::program::model::util::CodeUnitInsertionException("String start has no mapped memory");
                const auto remaining = block->getEnd()->subtract(address_) + 1;
                const auto limit = static_cast<int>(std::min<std::int64_t>(remaining, std::numeric_limits<int>::max()));
                length = stringType->getLength(program.getMemory(), address_, limit);
                if (length <= 0) throw ghidra::program::model::util::CodeUnitInsertionException("Terminated string has no terminator before block end");
            }
            DataUtilities::createData(program, address_, type_, length, mode_);
        }
        catch (const ghidra::program::model::util::CodeUnitInsertionException& error) { message_ = error.what(); return false; }
        return true;
    }
    /// Read source nullable diagnostic. @return Last checked insertion failure, initially null.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateStringCmd.java (getStatusMsg)
    std::optional<std::string> getStatusMsg() const override { return message_; }
    /// Read source command title. @return Exact Java title.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/data/CreateStringCmd.java (getName)
    std::string getName() const override { return "Create String"; }
};
}
