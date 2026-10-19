// Module purpose: provide the source disassembly worklist over the existing PE and
// Sleigh-backed concrete Program decoder. It controls seed/restriction/flow policy,
// inserts decoded instructions through the runtime Listing, and records flow edges;
// instruction semantics are never guessed from bytes or legacy analyzer code.
export module analyzers_new.Disassembler;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.runtime;
import analyzers_new.reference_types;
import analyzers_new.SourceType;
import analyzers_new.PseudoDisassembler;

export namespace ghidra::program::disassemble {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::lang;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::mem;
using namespace ghidra::program::model::symbol;
using ghidra::util::task::TaskMonitor;

/// Disassemble source address seeds through the concrete Sleigh-backed Program adapter.
class Disassembler {
public:
    /// Exact source bookmark category used by failed disassembly cleanup and reference recovery.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java
    static constexpr std::string_view ERROR_BOOKMARK_CATEGORY = "Bad Instruction";
private:
    /// Program and monitor are borrowed for the lifetime of the command instance.
    Program& program_;
    TaskMonitor& monitor_;
    /// Executable-only behavior is source-option controlled and defaults to false.
    bool restrictToExecute_;
    /// The source repeat guard counts consecutive equal instruction-byte patterns.
    int repeatPatternLimit_ = 4;
    AddressSet ignoredRepeatPatternSet_;

    /// Verify executable permission only when the source option requests it.
    /// @param address Candidate instruction address.
    /// @return True when its initialized block is executable or restriction is disabled.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java (isRestrictToExecuteMemory)
    bool permits(AddressPtr const& address) const {
        auto block = program_.getMemory().getBlock(address);
        return block && block->isInitialized() && (!restrictToExecute_ || block->isExecute());
    }

    /// Add newly decoded instruction flow edges and queue their destinations.
    /// @param instruction Decoded instruction inserted into Listing.
    /// @param followFlow Whether flow destinations should be queued.
    /// @param restricted Optional address set that bounds flow targets.
    /// @param pending Worklist receiving valid target starts.
    /// @param decoded Instruction byte ranges already handled in this invocation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java (flow/reference processing)
    void recordFlows(InstructionPtr const& instruction, bool followFlow,
        AddressSetView const* restricted, std::deque<std::pair<AddressPtr, bool>>& pending,
        AddressSet const& decoded) {
        auto const& flowType = instruction->getFlowType();
        // New instructions have no manager edges yet; source getFlows stays reference-derived for later callbacks.
        for (auto const& destination : instruction->getDefaultFlows()) {
            if (!destination || !flowType.isFlow()) {
                continue;
            }
            program_.getReferenceManager().addMemoryReference(instruction->getAddress(), destination,
                flowType, SourceType::ANALYSIS, CodeUnit::MNEMONIC);
            if (followFlow && (!restricted || restricted->contains(destination)) &&
                !decoded.contains(destination)) {
                pending.emplace_back(destination, true);
            }
        }
        auto fallthrough = instruction->getFallThrough();
        if (instruction->hasFallthrough() && fallthrough) {
            // Default fallthrough is implicit in the source prototype. A FALL_THROUGH reference stores
            // an actual override (InstructionDB.setFallThrough), not every sequential decoded edge.
            if (followFlow && (!restricted || restricted->contains(fallthrough)) &&
                !decoded.contains(fallthrough)) {
                pending.emplace_back(fallthrough, true);
            }
        }
    }

    /// Reject a repeated byte pattern once its consecutive-run limit is exceeded.
    /// @param instruction Decoded code unit supplying address and byte span.
    /// @param previous Previous instruction's byte sequence.
    /// @param repeatedCount Current consecutive count for this sequence.
    /// @return True when the current repeated sequence exceeds its active limit.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java (repeat-pattern guard)
    bool repeatsTooOften(InstructionPtr const& instruction,
        std::vector<std::int8_t>& previous, int& repeatedCount) const {
        if (repeatPatternLimit_ <= 0 || ignoredRepeatPatternSet_.contains(instruction->getAddress())) {
            previous.clear();
            repeatedCount = 0;
            return false;
        }
        std::vector<std::int8_t> bytes(static_cast<std::size_t>(instruction->getLength()));
        auto count = program_.getMemory().getBytes(instruction->getAddress(), bytes, 0,
            static_cast<int>(bytes.size()));
        if (count != static_cast<int>(bytes.size())) {
            previous.clear();
            repeatedCount = 0;
            return false;
        }
        if (bytes == previous) {
            ++repeatedCount;
        }
        else {
            previous = std::move(bytes);
            repeatedCount = 1;
        }
        return repeatedCount > repeatPatternLimit_;
    }

public:
    /// Construct from source Program managers, honoring the saved execute-only option.
    /// @param program Program supplying memory, options, decoder and listing.
    /// @param monitor Progress/cancellation monitor.
    /// @param listener Optional source message listener; null is accepted by current analyzers.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java
    Disassembler(Program& program, TaskMonitor& monitor, void* listener = nullptr)
        : program_(program), monitor_(monitor),
          restrictToExecute_(isRestrictToExecuteMemory(program)) { (void)listener; }

    /// Construct a disassembler using the original source factory name.
    /// @param program Program supplying the decoder and managers.
    /// @param monitor Progress/cancellation monitor.
    /// @param listener Optional message listener.
    /// @return Owning disassembler instance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java
    static std::shared_ptr<Disassembler> getDisassembler(Program& program, TaskMonitor& monitor,
        void* listener = nullptr) {
        return std::make_shared<Disassembler>(program, monitor, listener);
    }

    /// Read the source execute-memory restriction option with its false default.
    /// @param program Program option owner.
    /// @return Whether only initialized executable blocks may be disassembled.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java
    static bool isRestrictToExecuteMemory(Program& program) {
        return program.getOptions("Disassembler").getBoolean(
            "Restrict Disassembly to Executable Memory", false);
    }

    /// Set the source maximum consecutive identical instruction-byte pattern count.
    /// @param maxInstructions Positive consecutive count; nonpositive disables the guard.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java
    void setRepeatPatternLimit(int maxInstructions) { repeatPatternLimit_ = maxInstructions; }

    /// Exempt a source address set from repeated-byte detection.
    /// @param set Address region where a repetition may be intentional.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java
    void setRepeatPatternLimitIgnored(AddressSetView const& set) { ignoredRepeatPatternSet_ = AddressSet(set); }

    /// Disassemble undefined instructions within a start set and optionally follow flow.
    /// @param startSet Inclusive candidate ranges whose starts seed linear decoding.
    /// @param restrictedSet Optional hard bound for all followed flow targets.
    /// @param doFollowFlow Whether control flow and fallthrough are added to the worklist.
    /// @return Address set of decoded instruction bytes, including full instruction spans.
    /// @throws std::logic_error If Program is not the concrete Sleigh-backed runtime adapter.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java
    AddressSet disassemble(AddressSetView const& startSet, AddressSetView const* restrictedSet,
        RegisterValuePtr const& initialContext, bool doFollowFlow) {
        auto nativeProgram = dynamic_cast<ghidra::program::model::listing::InMemoryProgram*>(&program_);
        auto nativeListing = dynamic_cast<ghidra::program::model::listing::InMemoryListing*>(&program_.getListing());
        if (!nativeProgram || !nativeListing) {
            throw std::logic_error("Disassembly requires the analyzers_new Sleigh-backed InMemoryProgram");
        }

        AddressSet decoded;
        auto ranges = startSet.getAddressRanges(true);
        while (ranges.hasNext() && !monitor_.isCancelled()) {
            auto range = ranges.next();
            auto rawSeed = range->getMinAddress();
            // Keep mode and caller values local to this seed so decode context never leaks into Program state.
            ghidra::app::util::PseudoDisassemblerContext seedContext(program_.getProgramContext());
            auto seed = ghidra::app::util::PseudoDisassembler::getNormalizedDisassemblyAddress(
                program_, rawSeed);
            AddressSet seedBounds(range->getMinAddress(), range->getMaxAddress());
            if (seed && !seed->equals(rawSeed)) {
                seedBounds.addRange(seed, seed);
                auto modeContext = ghidra::app::util::PseudoDisassembler::
                    getTargetContextRegisterValueForDisassembly(program_, rawSeed);
                seedContext.setFutureRegisterValue(seed, modeContext);
            }
            // Initial context belongs to input seeds, not every later flow target.
            if (initialContext) {
                seedContext.setFutureRegisterValue(seed, initialContext);
            }
            std::deque<std::pair<AddressPtr, bool>> pending{{seed, false}};
            std::vector<std::int8_t> previousBytes;
            int repeatedCount = 0;
            while (!pending.empty() && !monitor_.isCancelled()) {
                auto [target, flowTarget] = pending.front();
                pending.pop_front();
                auto cursor = target;
                while (cursor && (flowTarget || seedBounds.contains(cursor)) && !monitor_.isCancelled()) {
                    if (decoded.contains(cursor) || (restrictedSet && !restrictedSet->contains(cursor)) ||
                        !permits(cursor)) {
                        break;
                    }
                    auto existingInstruction = program_.getListing().getInstructionContaining(cursor);
                    if (existingInstruction) {
                        break;
                    }
                    if (!program_.getListing().getUndefinedDataAt(cursor)) {
                        break;
                    }
                    auto alignment = std::max(1, program_.getLanguage().getInstructionAlignment());
                    if (cursor->getOffset() % alignment != 0) {
                        break;
                    }
                    ghidra::program::model::listing::InstructionPtr instruction;
                    try { instruction = nativeProgram->decodeInstruction(cursor, seedContext); }
                    catch (const ghidra::program::model::lang::UnknownInstructionException& error) {
                        // Original Disassembler marks a parse conflict and terminates only this block;
                        // invalid padding/candidate bytes are not an infrastructure or whole-run failure.
                        program_.getBookmarkManager().setBookmark(cursor, "Error",
                            std::string(ERROR_BOOKMARK_CATEGORY), error.what());
                        break;
                    }
                    if (!instruction || instruction->getLength() <= 0 ||
                        !instruction->getAddress()->equals(cursor) ||
                        (restrictedSet && !restrictedSet->contains(instruction->getMinAddress(),
                            instruction->getMaxAddress()))) {
                        break;
                    }
                    if (repeatsTooOften(instruction, previousBytes, repeatedCount)) {
                        break;
                    }
                    if (!program_.getListing().isUndefined(instruction->getMinAddress(), instruction->getMaxAddress())) {
                        // A decoded candidate may start in undefined bytes yet extend into an existing unit.
                        // Preserve existing code/data instead of letting checked insertion abort unrelated seeds.
                        break;
                    }
                    nativeListing->addInstruction(instruction);
                    decoded.addRange(instruction->getMinAddress(), instruction->getMaxAddress());
                    recordFlows(instruction, doFollowFlow, restrictedSet, pending, decoded);
                    try {
                        // The next physical byte is not a fallthrough after a return/unconditional branch.
                        // Follow only the source flow edge; queued branch destinations remain independent work.
                        cursor = doFollowFlow && instruction->hasFallthrough() ? instruction->getFallThrough() : nullptr;
                    }
                    catch (AddressOverflowException const&) {
                        cursor.reset();
                    }
                }
            }
        }
        return decoded;
    }

    /// Preserve the source no-context overload used by existing callers.
    /// @param startSet Inclusive candidate ranges whose starts seed linear decoding.
    /// @param restrictedSet Optional hard bound for all followed flow targets.
    /// @param doFollowFlow Whether control flow and fallthrough are added to the worklist.
    /// @return Address set of decoded instruction bytes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java
    AddressSet disassemble(AddressSetView const& startSet, AddressSetView const* restrictedSet,
        bool doFollowFlow) {
        return disassemble(startSet, restrictedSet, RegisterValuePtr{}, doFollowFlow);
    }
};
}
