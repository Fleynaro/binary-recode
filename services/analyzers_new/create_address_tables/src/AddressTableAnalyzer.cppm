/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *      http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: preserve the original address-table byte analyzer, including
// transaction-scoped definition filtering, one-table-per-invocation scheduling,
// wide-string rejection, probability-derived defaults and source quirks such as
// the four-byte consistency-test stride. AddressTable owns table extraction and
// mutation; this class retains the original orchestration and option behavior.
export module analyzers_new.AddressTableAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.analyzer;
import analyzers_new.task;
import analyzers_new.MessageLog;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;
import analyzers_new.analysis;
import analyzers_new.PseudoDisassembler;
import analyzers_new.AddressTable;

export namespace ghidra::app::plugin::core::disassembler {
using namespace ghidra::app::services;
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::mem;
using ghidra::app::plugin::core::analysis::AutoAnalysisManager;
using ghidra::app::util::PseudoDisassembler;
using ghidra::app::util::importer::MessageLog;
using ghidra::framework::options::Options;
using ghidra::util::task::TaskMonitor;

/// Byte-triggered table discovery with original deferred remainder semantics.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
class AddressTableAnalyzer : public AbstractAnalyzer {
    /// Original option descriptions, keyed by exact persisted display names below.
    static constexpr std::string_view DESCRIPTION = "Analyzes undefined data for address tables.";
    /// Minimum consecutive pointers considered a table.
    static constexpr std::string_view OPTION_NAME_MIN_TABLE_SIZE = "Minimum Table Size";
    /// Alignment used when testing candidate table starts.
    static constexpr std::string_view OPTION_NAME_TABLE_ALIGNMENT = "Table Alignment";
    /// Alignment required of individual pointer values.
    static constexpr std::string_view OPTION_NAME_PTR_ALIGNMENT = "Pointer Alignment";
    /// Whether discovered tables receive labels.
    static constexpr std::string_view OPTION_NAME_AUTO_LABEL_TABLE = "Auto Label Table";
    /// Lowest positive numeric value considered an address.
    static constexpr std::string_view OPTION_NAME_MIN_POINTER_ADDR = "Minimum Pointer Address";
    /// Original spelling is a persisted compatibility string.
    static constexpr std::string_view OPTION_NAME_MAX_POINTER_DIFF = "Maxmimum Pointer Distance";
    /// Restrict pointer extraction through relocations when applicable.
    static constexpr std::string_view OPTION_NAME_RELOCATION_GUIDE = "Relocation Table Guide";
    /// Permit table targets inside existing code/data units.
    static constexpr std::string_view OPTION_NAME_ALLOW_OFFCUT_REFERENCES = "Allow Offcut References";
protected:
    /// Original protected option name exposed to analyzer subclasses.
    static constexpr std::string_view OPTION_NAME_CREATE_BOOKMARKS = "Create Analysis Bookmarks";
private:
    /// Probability-derived size is computed lazily once the Program is available.
    std::int32_t minimumTableSize = -1;
    /// Original four-byte table alignment default.
    std::int32_t tableAlignment = 4;
    /// Original pointer-alignment default.
    std::int32_t ptrAlignment = 1;
    /// Original automatic-labeling default.
    bool autoLabelTable = false;
    /// Original analysis-bookmark default.
    bool createBookmarksEnabled = true;
    /// Source option default is 0x1024, distinct from AddressTable::MINIMUM_SAFE_ADDRESS.
    std::int64_t minPointerAddress = 0x1024;
    /// Maximum accepted absolute difference between consecutive targets.
    std::int64_t maxPointerDistance = 0xffffff;
    /// Whether relocatable programs restrict pointer candidates.
    bool relocationGuideEnabled = true;
    /// Whether offcut destinations pass the consistency check.
    bool allowOffcutReferences = false;
    /// Bookmark category used to avoid recreating an existing table.
    static constexpr std::string_view ADDRESS_TABLE_BOOKMARK_TYPENAME = "Address Table";
    /// Processor modes may encode a code-mode bit in a destination's low bit.
    bool processorHasLowBitCode = false;
    /// Last transaction whose defined locations were removed; Java initializes to zero.
    std::int64_t lastID = 0;

public:
    /// Register the analyzer before data-type propagation and retain its lazy default policy.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    AddressTableAnalyzer() : AbstractAnalyzer("Create Address Tables", std::string(DESCRIPTION), AnalyzerType::BYTE_ANALYZER) {
        setPriority(AnalysisPriority::DATA_TYPE_PROPOGATION.before());
        setSupportsOneTimeAnalysis();
        setDefaultEnablement(false);
    }

    /// Establish processor low-bit behavior and permit only 32- or 64-bit address spaces.
    /// @param program Program supplying its default address space and processor specification.
    /// @return True for exactly the original supported address widths.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    bool canAnalyze(Program& program) override {
        auto addrSize = program.getAddressFactory().getDefaultAddressSpace().getSize();
        processorHasLowBitCode = PseudoDisassembler::hasLowBitCodeModeInAddrValues(program);
        return addrSize == 32 || addrSize == 64;
    }

    /// Search until one table is created, then defer the exact unconsumed remainder.
    /// @param program Program whose searchable memory and transaction identity are used.
    /// @param incomingSet Original byte notification; copied for the source's reassignment semantics.
    /// @param monitor Progress/cancellation monitor; cancellation is propagated.
    /// @param log Original message log, unused directly by this method.
    /// @return True after discovery and any remainder scheduling.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    bool added(Program& program, AddressSetView const& incomingSet, TaskMonitor& monitor, MessageLog& log) override {
        auto& mgr = AutoAnalysisManager::getAnalysisManager(program);
        AddressSet addrSet = removeNonSearchableMemory(program, incomingSet);
        auto id = mgr.getProgram().getCurrentTransactionInfo().getID();
        if (id != lastID) {
            lastID = id;
            addrSet = removeDefined(program, addrSet);
        }
        if (addrSet.isEmpty()) {
            return true;
        }
        auto addrCount = program.getMemory().getNumAddresses();
        monitor.initialize(addrCount);
        monitor.setMessage("Analyze Address Tables");
        addrCount -= addrSet.getNumAddresses();
        auto minAddr = addrSet.getMinAddress();
        auto maxAddr = minAddr;
        auto addrIter = addrSet.getAddresses(true);
        bool didTable = false;
        while (!didTable && addrIter.hasNext()) {
            monitor.checkCancelled();
            ++addrCount;
            monitor.setProgress(addrCount);
            auto start = addrIter.next();
            maxAddr = start;
            if (start->getOffset() % tableAlignment != 0) {
                continue;
            }
            if ((addrCount % 2048) == 1) {
                monitor.setMessage("Analyze Tables " + start->toString());
            }
            auto addressTable = AddressTable::getEntry(program, start, monitor, true,
                minimumTableSize, ptrAlignment, 0, AddressTable::MINIMUM_SAFE_ADDRESS, relocationGuideEnabled);
            if (!addressTable) {
                continue;
            }
            didTable = processAddressTable(addressTable, program, mgr, monitor);
            auto tableByteLen = addressTable->getByteLength();
            addrCount += tableByteLen;
            try {
                maxAddr = start->addNoWrap(tableByteLen - 1);
                addrIter = addrSet.getAddresses(maxAddr->addNoWrap(1), true);
            }
            catch (AddressOverflowException const&) {
                // The original retains the current iterator after overflow.
            }
        }
        auto set = addrSet.subtract(program.getAddressFactory().getAddressSet(minAddr, maxAddr));
        if (!set.isEmpty()) {
            mgr.scheduleOneTimeAnalysis(shared_from_this(), set);
        }
        return true;
    }

private:
    /// Split at rejected entries and construct all valid portions of an extracted table.
    /// @param addressTable Current extracted table; reassigned locally to suffix tables.
    /// @param program Program receiving table data, bookmarks and disassembly context.
    /// @param mgr Original analysis manager used to schedule discovered code.
    /// @param monitor Cancellation monitor passed to table validation.
    /// @return True if at least one accepted table portion was processed.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    bool processAddressTable(std::shared_ptr<AddressTable> addressTable, Program& program,
        AutoAnalysisManager& mgr, TaskMonitor& monitor) {
        bool didTable = false;
        while (addressTable) {
            auto startTableAddr = addressTable->getTopAddress();
            auto tableLen = checkTable(*addressTable, program, monitor);
            auto bookmark = program.getBookmarkManager().getBookmark(addressTable->getTopAddress(),
                BookmarkType::ANALYSIS, ADDRESS_TABLE_BOOKMARK_TYPENAME);
            if (bookmark || tableLen < minimumTableSize) {
                addressTable = addressTable->newRemainingAddressTable(tableLen + 1);
                continue;
            }
            // Argument order is exactly the Java overload: createIndex=autoLabelTable,
            // autoLabel=false. It is intentionally not "corrected" during translation.
            addressTable->makeTable(program, 0, tableLen - 1, autoLabelTable, false);
            auto tableByteLen = addressTable->getByteLength(0, tableLen - 1, false);
            auto endTableAddr = startTableAddr->add(tableByteLen - 1);
            mgr.codeDefined(AddressSet(startTableAddr, endTableAddr));
            if (createBookmarksEnabled) {
                program.getBookmarkManager().setBookmark(addressTable->getTopAddress(), BookmarkType::ANALYSIS,
                    std::string(ADDRESS_TABLE_BOOKMARK_TYPENAME), "Address table[" + std::to_string(tableLen) + "] created");
            }
            auto validCodeList = addressTable->getFunctionEntries(program, 0);
            if (validCodeList && validCodeList->size() >= static_cast<std::size_t>(addressTable->getNumberAddressEntries())) {
                AddressSet validCodeSet;
                AddressSet validFuncSet;
                for (auto const& addr : *validCodeList) {
                    PseudoDisassembler::setTargetContextForDisassembly(program, addr);
                    if (!program.getListing().getCodeUnitContaining(addr)) {
                        validCodeSet.addRange(addr, addr);
                    }
                    // The original leaves validFuncSet empty: function creation is disabled here.
                }
                if (!validCodeSet.isEmpty()) {
                    mgr.disassemble(validCodeSet, AnalysisPriority::DATA_TYPE_PROPOGATION.before());
                }
                if (!validFuncSet.isEmpty()) {
                    // The original branch contains only commented-out function scheduling.
                }
            }
            addressTable = addressTable->newRemainingAddressTable(tableLen + 1);
            didTable = true;
        }
        return didTable;
    }

    /// Subtract defined non-pointer data and all instructions once per transaction.
    /// @param program Supplies listing iteration.
    /// @param incomingSet Candidate memory set.
    /// @return Set retaining undefined data and existing pointer data.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    AddressSet removeDefined(Program& program, AddressSetView const& incomingSet) {
        AddressSet subSet;
        auto definedData = program.getListing().getDefinedData(incomingSet, true);
        while (definedData.hasNext()) {
            auto data = definedData.next();
            auto dataType = data->getDataType();
            if (Undefined::isUndefined(dataType)) {
                continue;
            }
            if (data->isPointer()) {
                continue;
            }
            subSet.add(data->getMinAddress(), data->getMaxAddress());
        }
        auto addrSet = incomingSet.subtract(subSet);
        subSet = AddressSet();
        auto instructions = program.getListing().getInstructions(addrSet, true);
        while (instructions.hasNext()) {
            auto instruction = instructions.next();
            subSet.add(instruction->getMinAddress(), instruction->getMaxAddress());
        }
        addrSet = addrSet.subtract(subSet);
        return addrSet;
    }

    /// Restrict search to initialized loaded memory having at least one access attribute.
    /// @param program Supplies memory blocks and initialized-address set.
    /// @param incomingSet Requested search set.
    /// @return Candidate set excluding inaccessible/uninitialized blocks.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    AddressSet removeNonSearchableMemory(Program& program, AddressSetView const& incomingSet) {
        auto addrSet = incomingSet.intersect(program.getMemory().getLoadedAndInitializedAddressSet());
        auto blocks = program.getMemory().getBlocks();
        AddressSet badBlocks;
        for (auto const& memoryBlock : blocks) {
            if (memoryBlock->isWrite() || memoryBlock->isRead() || memoryBlock->isExecute()) {
                continue;
            }
            badBlocks.addRange(memoryBlock->getStart(), memoryBlock->getEnd());
        }
        return addrSet.subtract(badBlocks);
    }

    /// Return the length of the consistent prefix, retaining original four-byte probes.
    /// @param tableEntry Extracted address table.
    /// @param program Supplies target code units and memory for string rejection.
    /// @param monitor Cancellation monitor checked per pointer.
    /// @return Entries preceding the first inconsistent target/string/address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    std::int32_t checkTable(AddressTable& tableEntry, Program& program, TaskMonitor& monitor) {
        auto addrSet = tableEntry.getTableBody();
        auto possibleStrings = findPossibleStrings(program, addrSet, monitor);
        auto start = tableEntry.getTopAddress();
        auto tableLen = tableEntry.getNumberAddressEntries();
        auto const& addrs = tableEntry.getTableElements();
        for (std::int32_t i = 0; i < tableLen; ++i) {
            monitor.checkCancelled();
            auto tableEntryAddr = start->add(i * 4);
            auto targetAddr = addrs[i];
            if (possibleStrings.contains(tableEntryAddr)) {
                return i;
            }
            if (possibleStrings.contains(tableEntryAddr->add(3))) {
                return i;
            }
            if (tableEntryAddr->getOffset() > 0 && tableEntryAddr->getOffset() < minPointerAddress) {
                return i;
            }
            if (i > 0) {
                auto diff = addrs[i - 1]->subtract(addrs[i]);
                // Math.abs(Long.MIN_VALUE) remains negative in Java.
                if (diff != std::numeric_limits<std::int64_t>::min() && diff < 0) {
                    diff = -diff;
                }
                if (diff > maxPointerDistance) {
                    return i;
                }
            }
            auto cu = program.getListing().getCodeUnitContaining(targetAddr);
            if (!cu) {
                continue;
            }
            auto atStartOfCU = cu->getMinAddress()->equals(targetAddr);
            if (!allowOffcutReferences && !atStartOfCU) {
                if (!processorHasLowBitCode || !std::dynamic_pointer_cast<Instruction>(cu)) {
                    return i;
                }
            }
        }
        return tableLen;
    }

    /// Identify ASCII-range wide strings before pointers are defined over their bytes.
    /// @param program Supplies memory reads.
    /// @param addrSet Full candidate table body.
    /// @param monitor Cancellation monitor checked for each tested start.
    /// @return Inclusive ranges using the original extra terminal-byte endpoint.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    AddressSet findPossibleStrings(Program& program, AddressSetView const& addrSet, TaskMonitor& monitor) {
        AddressSet possibleStrSet;
        auto& memory = program.getMemory();
        auto addrIter = addrSet.getAddresses(true);
        auto maxBytes = addrSet.getNumAddresses();
        MemoryBufferImpl buffer(memory, addrSet.getMinAddress(), static_cast<std::int32_t>(maxBytes > 1024 ? 1024 : maxBytes));
        while (addrIter.hasNext()) {
            auto start = addrIter.next();
            monitor.checkCancelled();
            auto strLen = getWStrLen(buffer, start, static_cast<std::int32_t>(maxBytes / 2));
            if (strLen > 4) {
                auto numBytes = strLen * 2;
                addrIter = skipBytes(addrIter, addrSet, start, numBytes);
                possibleStrSet.addRange(start, start->add(numBytes));
                continue;
            }
        }
        return possibleStrSet;
    }

    /// Restart iteration after a candidate string, retaining the old iterator on overflow.
    /// @param iter Current iterator copied as the overflow fallback.
    /// @param addrSet Original candidate address set.
    /// @param start String start address, advanced locally.
    /// @param numBytes Number of bytes to advance.
    /// @return New iterator at the first address after the string, or original on overflow.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    AddressIterator skipBytes(AddressIterator iter, AddressSetView const& addrSet, AddressPtr start, std::int32_t numBytes) {
        try {
            start = start->addNoWrap(numBytes);
        }
        catch (AddressOverflowException const&) {
            return iter;
        }
        iter = addrSet.getAddresses(start, true);
        return iter;
    }

    /// Measure the original permissive English wide-string prefix including its terminator.
    /// @param memory Repositionable memory buffer.
    /// @param ad Candidate string start.
    /// @param max Maximum two-byte code units to read.
    /// @return Prefix length; inaccessible/non-English bytes return the prefix already read.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    std::int32_t getWStrLen(MemoryBufferImpl& memory, AddressPtr const& ad, std::int32_t max) {
        std::int32_t i = 0;
        memory.setPosition(ad);
        try {
            for (i = 0; i < max; ++i) {
                auto value = memory.getShort(2 * i);
                if (value == 0) {
                    return i + 1;
                }
                if (value != 0x09 && value != 0x0a && value != 0x0d && (value < 0x20 || value >= 0x7f)) {
                    return i;
                }
            }
        }
        catch (MemoryAccessException const&) {
            return i;
        }
        return i;
    }

public:
    /// Preserve the original unsupported-removal callback result.
    /// @param program Program receiving a removal event, unused by Java.
    /// @param set Removed-address notification, unused by Java.
    /// @param monitor Callback monitor, unused by Java.
    /// @param log Callback message log, unused by Java.
    /// @return False exactly as the original implementation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    bool removed(Program& program, AddressSetView const& set, TaskMonitor& monitor, MessageLog& log) override {
        return false;
    }

    /// Calculate the probability-based default enablement lazily.
    /// @param program Program whose mapped bytes and compiler pointer width determine the threshold.
    /// @return False only when the original TOO_MANY_ENTRIES sentinel is reached.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    bool getDefaultEnablement(Program& program) override {
        if (minimumTableSize == -1) {
            calculateMinimumTableSize(program);
        }
        return minimumTableSize != AddressTable::TOO_MANY_ENTRIES;
    }

private:
    /// Derive the original one-in-a-billion run threshold and clamp it to two entries.
    /// @param program Program supplying memory and data organization.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    void calculateMinimumTableSize(Program& program) {
        minimumTableSize = AddressTable::getThresholdRunOfValidPointers(program, AddressTable::BILLION_CASES);
        if (minimumTableSize < 2) {
            minimumTableSize = 2;
        }
    }

public:
    /// Register every original option and immediately apply the effective settings.
    /// @param options Mutable analyzer option group preserving original types and descriptions.
    /// @param program Program used by the lazy probability-derived minimum.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    void registerOptions(Options& options, Program& program) override {
        options.registerOption(OPTION_NAME_MIN_TABLE_SIZE, minimumTableSize, nullptr, "The minimum number of consecutive addresses that constitute an address table");
        options.registerOption(OPTION_NAME_TABLE_ALIGNMENT, tableAlignment, nullptr, "Only check for tables aligned to this number of bytes.");
        options.registerOption(OPTION_NAME_PTR_ALIGNMENT, ptrAlignment, nullptr, "Only check for ptr table entries aligned to this number of bytes.");
        options.registerOption(OPTION_NAME_AUTO_LABEL_TABLE, autoLabelTable, nullptr, "Label the start of the table and each entry as part of the table.");
        options.registerOption(OPTION_NAME_RELOCATION_GUIDE, relocationGuideEnabled, nullptr, "Select this check box to use relocation table entries to guide pointer analysis.");
        options.registerOption(OPTION_NAME_ALLOW_OFFCUT_REFERENCES, allowOffcutReferences, nullptr, "Allow table entries that are offcut references to defined data or instructions.");
        options.registerOption(OPTION_NAME_MIN_POINTER_ADDR, minPointerAddress, nullptr, "Minimum Address that any value is considered a pointer");
        options.registerOption(OPTION_NAME_MAX_POINTER_DIFF, maxPointerDistance, nullptr, "Maximum distance in bytes between pointers before the table is broken up.");
        options.registerOption(OPTION_NAME_CREATE_BOOKMARKS, createBookmarksEnabled, nullptr, "If checked, an analysis bookmark will be created at each location where an address table is constructed.");
        optionsChanged(options, program);
    }

    /// Refresh all original option fields with their prior values as fallbacks.
    /// @param options Analyzer option group to read.
    /// @param program Program needed when the threshold has not yet been initialized.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    void optionsChanged(Options& options, Program& program) override {
        if (minimumTableSize == -1) {
            calculateMinimumTableSize(program);
        }
        minimumTableSize = options.getInt(OPTION_NAME_MIN_TABLE_SIZE, minimumTableSize);
        tableAlignment = options.getInt(OPTION_NAME_TABLE_ALIGNMENT, tableAlignment);
        ptrAlignment = options.getInt(OPTION_NAME_PTR_ALIGNMENT, ptrAlignment);
        autoLabelTable = options.getBoolean(OPTION_NAME_AUTO_LABEL_TABLE, autoLabelTable);
        relocationGuideEnabled = options.getBoolean(OPTION_NAME_RELOCATION_GUIDE, relocationGuideEnabled);
        allowOffcutReferences = options.getBoolean(OPTION_NAME_ALLOW_OFFCUT_REFERENCES, allowOffcutReferences);
        minPointerAddress = options.getLong(OPTION_NAME_MIN_POINTER_ADDR, minPointerAddress);
        maxPointerDistance = options.getLong(OPTION_NAME_MAX_POINTER_DIFF, maxPointerDistance);
        createBookmarksEnabled = options.getBoolean(OPTION_NAME_CREATE_BOOKMARKS, createBookmarksEnabled);
    }
};
}
