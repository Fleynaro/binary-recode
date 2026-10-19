// Module purpose: port the instruction-flow clearing/repair path required by
// CallFixupAnalyzer. It computes a protected flow closure from actual Listing and
// ReferenceManager records, clears only selected code units, removes stale error
// bookmarks, and re-disassembles externally referenced or declared entry points.
export module analyzers_new.ClearFlowAndRepairCmd;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.command;
import analyzers_new.CreateFunctionCmd;
import analyzers_new.DisassembleCommand;

export namespace ghidra::app::plugin::core::clear {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::symbol;
using ghidra::app::cmd::disassemble::DisassembleCommand;
using ghidra::app::cmd::function::CreateFunctionCmd;
using ghidra::program::database::function::OverlappingFunctionException;
using ghidra::util::task::TaskMonitor;
using ghidra::util::exception::CancelledException;
using ghidra::framework::cmd::BackgroundCommand;

/// Clear stale code flow while retaining protected ranges and repairing surviving entries.
class ClearFlowAndRepairCmd final : public BackgroundCommand<Program> {
    /// Requested start addresses and protected addresses are owned snapshots.
    AddressSet startAddresses_;
    AddressSet protectedAddresses_;
    /// Source clear switches remain independent so data and labels are preserved when requested.
    bool clearData_;
    bool clearLabels_;
    bool repair_;
    bool repairFunctions_;
    /// Last inclusive range selected for clearing; retained for post-command inspection.
    AddressSet clearSet_;

    /// Add one protected-aware range to the clear closure.
    /// @param range Candidate region selected by code/data traversal.
    /// @param output Mutable clear set.
    /// @return True when at least one candidate address remains unprotected.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java (protected clear-set subtraction)
    bool addUnprotectedRange(AddressSetView const& range, AddressSet& output) const {
        auto ranges = range.getAddressRanges(true);
        bool changed = false;
        while (ranges.hasNext()) {
            auto item = ranges.next();
            AddressSet remaining(item->getMinAddress(), item->getMaxAddress());
            auto protectedRanges = protectedAddresses_.getAddressRanges(true);
            while (protectedRanges.hasNext()) {
                auto protectedRange = protectedRanges.next();
                remaining.deleteRange(protectedRange->getMinAddress(), protectedRange->getMaxAddress());
            }
            if (!remaining.isEmpty()) {
                output.add(remaining);
                changed = true;
            }
        }
        return changed;
    }

    /// Collect incoming flow destinations and external entries before code is removed.
    /// @param program Program whose current graph identifies surviving entries.
    /// @param clearSet Code/data ranges scheduled for removal.
    /// @return Address seeds that must be decoded again after clearing.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java (repairFlowsInto)
    AddressSet collectRepairSeeds(Program& program, AddressSetView const& clearSet) const {
        AddressSet seeds;
        auto addresses = clearSet.getAddresses(true);
        while (addresses.hasNext()) {
            auto address = addresses.next();
            auto incoming = program.getReferenceManager().getReferencesTo(address);
            while (incoming.hasNext()) {
                auto reference = incoming.next();
                if (reference->getReferenceType().isFlow() &&
                    !clearSet.contains(reference->getFromAddress()) && !protectedAddresses_.contains(address)) {
                    seeds.addRange(address, address);
                    break;
                }
            }
            if (program.getSymbolTable().isExternalEntryPoint(address) && !protectedAddresses_.contains(address)) {
                seeds.addRange(address, address);
            }
        }
        return seeds;
    }

    /// Remove explicit labels only when the requested source option permits it.
    /// @param program Program whose symbol table owns labels.
    /// @param clearSet Address region being removed.
    /// @param monitor Cancellation monitor.
    /// @throws CancelledException When cancellation is requested.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java (ClearCmd SYMBOLS option)
    void removeLabels(Program& program, AddressSetView const& clearSet, TaskMonitor& monitor) const {
        if (!clearLabels_) {
            return;
        }
        auto addresses = clearSet.getAddresses(true);
        while (addresses.hasNext()) {
            monitor.checkCancelled();
            for (auto const& symbol : program.getSymbolTable().getSymbols(addresses.next())) {
                if (symbol && symbol->getSymbolType() == SymbolType::LABEL &&
                    !symbol->isDynamic()) {
                    symbol->deleteSymbol();
                }
            }
        }
    }

public:
    /// Construct a flow-clear command for one candidate instruction address.
    /// @param startAddress Start whose outgoing flow closure may be removed.
    /// @param clearData Whether defined data may also be removed.
    /// @param clearLabels Whether labels in cleared ranges may be removed.
    /// @param repair Whether surviving incoming flow is re-disassembled.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java
    ClearFlowAndRepairCmd(AddressPtr startAddress, bool clearData, bool clearLabels, bool repair)
        : ClearFlowAndRepairCmd(AddressSet(startAddress, startAddress), nullptr,
              clearData, clearLabels, repair) {}

    /// Construct a flow-clear command for an address set.
    /// @param startAddresses Candidate starts.
    /// @param clearData Whether defined data may also be removed.
    /// @param clearLabels Whether labels in cleared ranges may be removed.
    /// @param repair Whether surviving incoming flow is re-disassembled.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java
    ClearFlowAndRepairCmd(AddressSetView const& startAddresses, bool clearData,
        bool clearLabels, bool repair)
        : ClearFlowAndRepairCmd(startAddresses, nullptr, clearData, clearLabels, repair) {}

    /// Preserve the source protected-set value overload used by call-fixup repair.
    /// @param startAddresses Candidate starts.
    /// @param protectedSet Locations that must remain untouched.
    /// @param clearData Whether defined data may also be removed.
    /// @param clearLabels Whether labels in cleared ranges may be removed.
    /// @param repair Whether surviving incoming flow is re-disassembled.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java
    ClearFlowAndRepairCmd(AddressSetView const& startAddresses, AddressSetView const& protectedSet,
        bool clearData, bool clearLabels, bool repair)
        : ClearFlowAndRepairCmd(startAddresses, std::addressof(protectedSet),
              clearData, clearLabels, repair) {}

    /// Construct a protected flow-clear command used by call-fixup repair.
    /// @param startAddresses Candidate instruction/data starts.
    /// @param protectedSet Locations that must remain untouched; null means empty.
    /// @param clearData Whether defined data may also be removed.
    /// @param clearLabels Whether labels in cleared ranges may be removed.
    /// @param repair Whether surviving incoming flow is re-disassembled.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java
    ClearFlowAndRepairCmd(AddressSetView const& startAddresses, AddressSetView const* protectedSet,
        bool clearData, bool clearLabels, bool repair)
        : BackgroundCommand<Program>("Clear Flow", false, true, true),
          startAddresses_(startAddresses), clearData_(clearData), clearLabels_(clearLabels),
          repair_(repair), repairFunctions_(repair) {
        if (protectedSet) {
            protectedAddresses_.add(*protectedSet);
        }
    }

    /// Clear flow-reachable instruction/data and repair references from surviving sources.
    /// @param program Program whose Listing, function, symbol and reference state is changed.
    /// @param monitor Cancellation/progress monitor.
    /// @return False only when cancelled; errors from concrete manager mutations remain visible.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java
    bool applyTo(Program& program, TaskMonitor& monitor) override {
        try {
            clearSet_ = AddressSet{};
            monitor.setMessage("Examining code flow...");
            auto& listing = program.getListing();
            AddressSet todo;
            auto inputRanges = startAddresses_.getAddressRanges(true);
            while (inputRanges.hasNext()) {
                monitor.checkCancelled();
                auto range = inputRanges.next();
                AddressSet selectedRange(range->getMinAddress(), range->getMaxAddress());
                auto instructions = listing.getInstructions(selectedRange, true);
                while (instructions.hasNext()) {
                    auto instruction = instructions.next();
                    if (program.getFunctionManager().getFunctionAt(instruction->getMinAddress())) {
                        continue;
                    }
                    if (instruction->getDelaySlotDepth() > 0) {
                        continue;
                    }
                    auto fallFrom = instruction->getFallFrom();
                    if (fallFrom && startAddresses_.contains(fallFrom)) {
                        continue;
                    }
                    todo.addRange(instruction->getMinAddress(), instruction->getMinAddress());
                }
                auto dataUnits = listing.getDefinedData(selectedRange, true);
                while (dataUnits.hasNext()) {
                    auto data = dataUnits.next();
                    if (data->isDefined() && clearData_) {
                        todo.addRange(data->getMinAddress(), data->getMaxAddress());
                    }
                }
            }

            AddressSet visited;
            std::vector<AddressPtr> pending;
            auto starts = todo.getAddresses(true);
            while (starts.hasNext()) {
                pending.push_back(starts.next());
            }
            while (!pending.empty()) {
                monitor.checkCancelled();
                auto address = pending.back();
                pending.pop_back();
                if (!address || visited.contains(address) || protectedAddresses_.contains(address)) {
                    continue;
                }
                visited.addRange(address, address);
                auto instruction = listing.getInstructionAt(address);
                if (!instruction) {
                    auto data = listing.getDefinedDataAt(address);
                    if (data && clearData_) {
                        addUnprotectedRange(AddressSet(data->getMinAddress(), data->getMaxAddress()), clearSet_);
                    }
                    continue;
                }
                addUnprotectedRange(AddressSet(instruction->getMinAddress(), instruction->getMaxAddress()), clearSet_);
                // Flow edges and fallthrough are traversed separately because either can exist alone.
                for (auto const& reference : program.getReferenceManager().getReferencesFrom(address)) {
                    if (reference->getReferenceType().isFlow() &&
                        !protectedAddresses_.contains(reference->getToAddress())) {
                        pending.push_back(reference->getToAddress());
                    }
                }
                auto fallthrough = instruction->getFallThrough();
                if (fallthrough && !protectedAddresses_.contains(fallthrough)) {
                    pending.push_back(fallthrough);
                }
            }

            clearSet_.deleteSet(protectedAddresses_);
            auto repairSeeds = repair_ ? collectRepairSeeds(program, clearSet_) : AddressSet{};
            removeLabels(program, clearSet_, monitor);
            auto overlappingFunctions = program.getFunctionManager().getFunctionsOverlapping(clearSet_);
            std::vector<FunctionPtr> functions;
            while (overlappingFunctions.hasNext()) {
                functions.push_back(overlappingFunctions.next());
            }
            auto clearRanges = clearSet_.getAddressRanges(true);
            while (clearRanges.hasNext()) {
                monitor.checkCancelled();
                auto range = clearRanges.next();
                listing.clearCodeUnits(range->getMinAddress(), range->getMaxAddress(), false);
            }
            if (repair_) {
                clearBadBookmarks(program, clearSet_, monitor);
                if (!repairSeeds.isEmpty()) {
                    DisassembleCommand disassemble(repairSeeds, nullptr, true);
                    disassemble.applyTo(program, monitor);
                }
            }
            if (repairFunctions_) {
                for (auto const& function : functions) {
                    monitor.checkCancelled();
                    try {
                        if (program.getFunctionManager().getFunctionAt(function->getEntryPoint())) {
                            CreateFunctionCmd::fixupFunctionBody(program, function, monitor);
                        }
                        else if (listing.getInstructionAt(function->getEntryPoint())) {
                            CreateFunctionCmd create(function->getEntryPoint());
                            create.applyTo(program, monitor);
                        }
                    }
                    catch (OverlappingFunctionException const&) {
                        // A surviving function outside this repair's clear set owns the conflicting bytes.
                    }
                }
            }
            return !monitor.isCancelled();
        }
        catch (CancelledException const&) {
            return false;
        }
    }

    /// Remove source error bookmarks across an address region before re-disassembly.
    /// @param program Program whose bookmark manager owns errors.
    /// @param addresses Region where stale decode errors are no longer authoritative.
    /// @param monitor Cancellation/progress monitor.
    /// @return No value; manager performs the actual removal.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java (clearBadBookmarks)
    static void clearBadBookmarks(Program& program, AddressSetView const& addresses, TaskMonitor& monitor) {
        program.getBookmarkManager().removeBookmarks(addresses, BookmarkType::ERROR, monitor);
    }

    /// Remove source error bookmarks from one inclusive address range.
    /// @param program Program whose bookmark manager owns errors.
    /// @param start First address in the error region.
    /// @param end Last address in the error region.
    /// @param monitor Cancellation/progress monitor.
    /// @return No value; manager performs the actual removal.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java (clearBadBookmarks)
    static void clearBadBookmarks(Program& program, AddressPtr const& start, AddressPtr const& end,
        TaskMonitor& monitor) {
        clearBadBookmarks(program, AddressSet(start, end), monitor);
    }
};
}
