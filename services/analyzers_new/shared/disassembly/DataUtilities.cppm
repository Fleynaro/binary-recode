// Module purpose: transfer the directly used data-definition policy from Ghidra's
// DataUtilities, preserving safe conflict clearing and insertion retries. It keeps
// data mutation in Listing while centralizing the source mode and range invariants.
export module analyzers_new.DataUtilities;
import std;
import analyzers_new.model;
export import analyzers_new.CodeUnitInsertionException;

export namespace ghidra::program::model::data {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::mem;
using ghidra::program::model::util::CodeUnitInsertionException;

/// Source utility for safe replacement and verification of listing data units.
class DataUtilities final {
public:
    /// Choose which existing data may be removed to make room for a new definition.
    enum class ClearDataMode {
        /// Confirm the wider type fits, then remove only the code unit at the requested start.
        CHECK_FOR_SPACE,
        /// Remove the one conflicting code unit at the requested start.
        CLEAR_SINGLE_DATA,
        /// Remove only conflicts made entirely of Undefined data.
        CLEAR_ALL_UNDEFINED_CONFLICT_DATA,
        /// Remove Undefined data and untyped default pointers.
        CLEAR_ALL_DEFAULT_CONFLICT_DATA,
        /// Remove any data conflict, but never an instruction.
        CLEAR_ALL_CONFLICT_DATA
    };

private:
    /// Rebuild an existing pointer nesting with a replacement target at its base.
    /// @param pointer Existing pointer whose width chain is retained.
    /// @param target New pointed-to type at the innermost level.
    /// @return Newly constructed pointer chain using source widths.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataUtilities.java
    static DataTypePtr stackPointers(Pointer const& pointer, DataTypePtr target) {
        auto nested = std::dynamic_pointer_cast<Pointer>(pointer.getDataType());
        auto const width = pointer.hasLanguageDependantLength() ? -1 : pointer.getLength();
        if (nested) {
            target = stackPointers(*nested, std::move(target));
        }
        return std::make_shared<PointerDataType>(std::move(target), width);
    }

    /// Recognize the source untyped/default-pointer category for clearing policy.
    /// @param type Existing type under consideration.
    /// @return True for an untyped pointer or one to the source default type.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataUtilities.java
    static bool isDefaultData(DataTypePtr const& type) {
        if (!type) {
            return false;
        }
        if (Undefined::isUndefined(type)) {
            return true;
        }
        auto pointer = std::dynamic_pointer_cast<Pointer>(type);
        if (!pointer) {
            return false;
        }
        auto pointedTo = pointer->getDataType();
        return !pointedTo || pointedTo == DataType::DEFAULT;
    }

    /// Decide whether an existing defined type is protected by a clear policy.
    /// @param type Existing data type.
    /// @param mode Source conflict-clearing mode.
    /// @return True when this existing unit is not eligible for deletion.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataUtilities.java
    static bool clearingDenied(DataTypePtr const& type, ClearDataMode mode) {
        if (mode == ClearDataMode::CLEAR_ALL_UNDEFINED_CONFLICT_DATA &&
            !Undefined::isUndefined(type)) {
            return true;
        }
        if (mode == ClearDataMode::CLEAR_ALL_DEFAULT_CONFLICT_DATA && !isDefaultData(type)) {
            return true;
        }
        return false;
    }

public:
    /// Apply one of the source conflict policies before asking Listing to define data.
    /// @param program Program owning the memory and Listing managers.
    /// @param address Start of the requested data unit.
    /// @param dataType Resolved data type to create.
    /// @param length Explicit length for length-aware types, or nonpositive for type length.
    /// @param stack Whether source pointer stacking is requested.
    /// @param clearMode Original conflict-clearing policy.
    /// @return Created or already-equivalent data unit.
    /// @throws CodeUnitInsertionException If the request is unmapped, overlaps code, or violates its clear policy.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataUtilities.java
    static DataPtr createData(Program& program, AddressPtr const& address, DataTypePtr const& dataType,
        std::int32_t length, bool stack, ClearDataMode clearMode) {
        if (!address || !dataType) {
            throw CodeUnitInsertionException("Could not create Data at a null address or data type");
        }
        auto& listing = program.getListing();
        auto existing = listing.getDataAt(address);
        if (!existing && clearMode != ClearDataMode::CHECK_FOR_SPACE) {
            existing = listing.getDataContaining(address);
        }
        if (!existing) {
            throw CodeUnitInsertionException("Could not create Data at address " + address->toString());
        }
        auto existingType = existing->getDataType();
        bool const parentData = !existing->getAddress()->equals(address);
        if (!parentData && !stack && clearingDenied(existingType, clearMode)) {
            throw CodeUnitInsertionException("Existing data is protected by the selected clear mode");
        }
        if (existing->isDefined() && dataType->isEquivalent(existingType)) {
            return existing;
        }

        auto appliedType = reconcileAppliedDataType(existingType, dataType, stack);
        appliedType = program.getDataTypeManager().resolve(appliedType, nullptr);
        auto dataLength = length > 0 ? length : appliedType->getLength();
        if (dataLength <= 0) {
            throw CodeUnitInsertionException("Could not create data with a nonpositive storage length");
        }

        AddressPtr end;
        try {
            end = address->addNoWrap(dataLength - 1);
        }
        catch (AddressOverflowException const&) {
            throw CodeUnitInsertionException("Data definition exceeds its address-space boundary");
        }
        auto block = program.getMemory().getBlock(address);
        if (!block || !block->contains(end)) {
            throw CodeUnitInsertionException("Data definition is not contained in one mapped memory block");
        }
        AddressSet requested(address, end);
        if (listing.getInstructions(requested, true).hasNext()) {
            throw CodeUnitInsertionException("Could not create data over an instruction");
        }
        if (stack && existing->isPointer() && std::dynamic_pointer_cast<Pointer>(appliedType)) {
            // Source pointer stacking clears the existing unit before attempting the wider pointer type.
            listing.clearCodeUnits(address, address, false);
        }
        try {
            return listing.createData(address, appliedType, dataLength);
        }
        catch (CodeUnitInsertionException const&) {
            // Source retries only after verifying the entire replacement span and its selected clear policy.
        }

        auto conflicts = listing.getDefinedData(requested, true);
        while (conflicts.hasNext()) {
            auto conflict = conflicts.next();
            if (!conflict || conflict->getMaxAddress()->compareTo(address) < 0 ||
                conflict->getMinAddress()->compareTo(end) > 0) {
                continue;
            }
            if (clearMode != ClearDataMode::CLEAR_ALL_CONFLICT_DATA &&
                clearMode != ClearDataMode::CLEAR_SINGLE_DATA &&
                clearingDenied(conflict->getDataType(), clearMode)) {
                throw CodeUnitInsertionException("Not enough space to create DataType " + appliedType->getDisplayName());
            }
            if (clearMode == ClearDataMode::CHECK_FOR_SPACE && !parentData &&
                conflict->getMinAddress()->compareTo(existing->getMaxAddress()) > 0) {
                throw CodeUnitInsertionException("Not enough space to create DataType " + appliedType->getDisplayName());
            }
        }
        if (clearMode == ClearDataMode::CHECK_FOR_SPACE || clearMode == ClearDataMode::CLEAR_SINGLE_DATA) {
            listing.clearCodeUnits(address, address, false);
        }
        else {
            listing.clearCodeUnits(address, end, false);
        }
        return listing.createData(address, appliedType, dataLength);
    }

    /// Forward the source overload which does not request pointer stacking.
    /// @param program Program receiving Listing mutation.
    /// @param address Start of the requested data unit.
    /// @param dataType Type to create.
    /// @param length Explicit length for length-aware types, or nonpositive for type length.
    /// @param clearMode Original conflict policy.
    /// @return Created or already-equivalent data.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataUtilities.java
    static DataPtr createData(Program& program, AddressPtr const& address, DataTypePtr const& dataType,
        std::int32_t length, ClearDataMode clearMode) {
        return createData(program, address, dataType, length, false, clearMode);
    }

    /// Match source pointer stacking and required function-definition pointer conversion.
    /// @param originalDataType Existing data type, if available.
    /// @param newDataType Requested type.
    /// @param stack Whether explicit pointer stacking is enabled.
    /// @return The transformed type or the original request when no source conversion applies.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataUtilities.java
    static DataTypePtr reconcileAppliedDataType(DataTypePtr const& originalDataType,
        DataTypePtr const& newDataType, bool stack) {
        auto newPointer = std::dynamic_pointer_cast<Pointer>(newDataType);
        auto oldPointer = std::dynamic_pointer_cast<Pointer>(originalDataType);
        if (stack && newPointer && oldPointer && !newPointer->getDataType()) {
            return std::make_shared<PointerDataType>(originalDataType,
                oldPointer->hasLanguageDependantLength() ? -1 : oldPointer->getLength());
        }
        if (stack && newPointer && oldPointer) {
            return newDataType;
        }
        if (stack && oldPointer) {
            return stackPointers(*oldPointer, newDataType);
        }
        return newDataType;
    }

    /// Test whether an ordered range lies in one memory block and contains only Undefined units.
    /// @param program Program supplying memory and listing state.
    /// @param startAddress Inclusive beginning of the candidate range.
    /// @param endAddress Inclusive end; must not precede the start.
    /// @return True only when the entire range is mapped in one block and Listing reports Undefined data.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataUtilities.java
    static bool isUndefinedRange(Program& program, AddressPtr const& startAddress, AddressPtr const& endAddress) {
        if (!startAddress || !endAddress || startAddress->compareTo(endAddress) > 0) {
            return false;
        }
        auto block = program.getMemory().getBlock(startAddress);
        return block && block->contains(endAddress) && program.getListing().isUndefined(startAddress, endAddress);
    }
};
}
