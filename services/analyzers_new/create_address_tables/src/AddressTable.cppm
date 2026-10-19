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
// Module purpose: translate the shared AddressTable extraction and mutation
// dependency used by AddressTableAnalyzer and OperandReferenceAnalyzer. Tables
// retain pointer targets, optional byte-index tails, skip amounts and negative
// indexing state. All original source paths, rejection branches, switch-table
// feedback, context merges, collision rules and probability defaults are kept.
export module analyzers_new.AddressTable;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.SourceType;
import analyzers_new.reference_types;
import analyzers_new.JavaHashSet;
import analyzers_new.DisassembleCommand;
import analyzers_new.CreateFunctionCmd;
import analyzers_new.AddLabelCmd;
import analyzers_new.PseudoDisassembler;
import analyzers_new.DataUtilities;
import analyzers_new.StringDataTypes;
import analyzers_new.Msg;

export namespace ghidra::app::plugin::core::disassembler {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::mem;
using namespace ghidra::program::model::lang;
using namespace ghidra::program::model::symbol;
using ghidra::app::cmd::disassemble::DisassembleCommand;
using ghidra::app::cmd::function::CreateFunctionCmd;
using ghidra::app::cmd::label::AddLabelCmd;
using ghidra::app::util::PseudoDisassembler;
using ghidra::util::task::TaskMonitor;
using ghidra::util::datastruct::JavaHashSet;
using ghidra::util::exception::DuplicateNameException;
using ghidra::util::exception::InvalidInputException;
using ghidra::program::model::util::CodeUnitInsertionException;
using ghidra::program::database::function::OverlappingFunctionException;

/// In-memory analogue of the original mutable table descriptor; Program owns entities.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
class AddressTable {
public:
    /// Original probability denominator, despite the approximate human-readable name.
    static constexpr std::int32_t BILLION_CASES = 1024 * 1024 * 1024;
    /// Sentinel returned when memory occupies the complete pointer-value space.
    static constexpr std::int32_t TOO_MANY_ENTRIES = 1024 * 1024;
    /// Conservative minimum positive pointer value used by callers.
    static constexpr std::int32_t MINIMUM_SAFE_ADDRESS = 1024;

private:
    /// Named property marking switch tables awaiting newly discovered code.
    static constexpr std::string_view TABLE_IN_PROGRESS_PROPERTY_NAME = "TableInProgress";
    /// Generated address-table label prefix.
    static constexpr std::string_view NAME_PREFIX = "AddrTable";
    /// Generated secondary byte-index label prefix.
    static constexpr std::string_view INDEX_PREFIX = "IndexToAddrTable";
    /// First pointer-storage address.
    AddressPtr topAddress;
    /// Ordered target addresses; mutable through changeEntry/truncate.
    std::vector<AddressPtr> tableElements;
    /// Optional secondary byte-index start.
    AddressPtr topIndexAddress;
    /// Number of one-byte entries in the optional secondary index.
    std::int32_t indexLen = 0;
    /// Bytes skipped after each pointer during extraction and pointer creation.
    std::int32_t skipAmount = 0;
    /// Whether switch labels should express negative indexing.
    bool negativeTable = false;
    /// Storage width of each pointer; some source length helpers intentionally omit skips.
    std::int32_t addrSize = 4;
    /// Whether the data organization's shifted-address type is required.
    bool shiftedAddr = false;

    /// Render Java unsigned hexadecimal integer/long text used in generated labels.
    /// @param value Two's-complement bits to render without leading zeroes.
    /// @return Lowercase hexadecimal spelling.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java (Integer/Long.toHexString calls)
    static std::string hex(std::uint64_t value) {
        std::array<char, 16> buffer{};
        auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16);
        return std::string(buffer.data(), result.ptr);
    }

public:
    /// Construct a pointer-only table, retaining original target object identities.
    /// @param topAddress First pointer's storage address.
    /// @param tableElements Ordered extracted target addresses.
    /// @param addrByteSize Pointer width in bytes.
    /// @param skipAmount Bytes skipped between pointers.
    /// @param shiftedAddr Whether shifted-pointer data is used.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    AddressTable(AddressPtr topAddress, std::vector<AddressPtr> tableElements, std::int32_t addrByteSize,
        std::int32_t skipAmount, bool shiftedAddr)
        : AddressTable(std::move(topAddress), std::move(tableElements), nullptr, 0, addrByteSize, skipAmount, shiftedAddr) {}

    /// Construct a table with an optional secondary byte index.
    /// @param topAddress First pointer storage location.
    /// @param tableElements Ordered target address objects.
    /// @param topIndexAddress Optional index start; null means no index.
    /// @param indexLen Secondary byte count.
    /// @param addrByteSize Pointer storage width.
    /// @param skipAmount Bytes skipped after each pointer.
    /// @param shiftedAddr Whether addresses use the data organization's pointer shift.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    AddressTable(AddressPtr topAddress, std::vector<AddressPtr> tableElements, AddressPtr topIndexAddress,
        std::int32_t indexLen, std::int32_t addrByteSize, std::int32_t skipAmount, bool shiftedAddr)
        : topAddress(std::move(topAddress)), tableElements(std::move(tableElements)), topIndexAddress(std::move(topIndexAddress)),
          indexLen(indexLen), skipAmount(skipAmount), addrSize(addrByteSize), shiftedAddr(shiftedAddr) {}

    /// Produce the original suffix-table descriptor after a rejected entry.
    /// @param startPos First remaining target index; must be strictly inside a non-indexed table.
    /// @return New suffix table or null when no valid suffix exists.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::shared_ptr<AddressTable> newRemainingAddressTable(std::int32_t startPos) {
        if (topIndexAddress) {
            return nullptr;
        }
        if (startPos <= 0 || startPos >= static_cast<std::int32_t>(tableElements.size())) {
            return nullptr;
        }
        auto byteLength = getByteLength(0, startPos - 1, false);
        auto newTop = topAddress->add(byteLength);
        std::vector<AddressPtr> newElementArray(tableElements.begin() + startPos, tableElements.end());
        return std::make_shared<AddressTable>(newTop, std::move(newElementArray), addrSize, skipAmount, shiftedAddr);
    }

    /// Return the first pointer-storage address.
    /// @return Shared original address object.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    AddressPtr getTopAddress() const { return topAddress; }

    /// Compute source table length; skipped bytes are deliberately not included.
    /// @return Pointer count times width, plus an optional index length.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::int32_t getByteLength() const {
        auto length = static_cast<std::int32_t>(tableElements.size()) * addrSize;
        if (topIndexAddress) {
            length += indexLen;
        }
        return length;
    }

    /// Compute source length for an inclusive pointer subrange.
    /// @param start First pointer index.
    /// @param end Last pointer index, inclusive.
    /// @param includeIndex Whether an existing index tail contributes to the result.
    /// @return Original pointer-width arithmetic without skipped bytes.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::int32_t getByteLength(std::int32_t start, std::int32_t end, bool includeIndex) const {
        auto length = ((end - start) + 1) * addrSize;
        if (includeIndex && topIndexAddress) {
            length += indexLen;
        }
        return length;
    }

    /// Return target count as the Java array's signed length.
    /// @return Number of extracted pointer entries.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::int32_t getNumberAddressEntries() const { return static_cast<std::int32_t>(tableElements.size()); }

    /// Expose the original mutable target-array contents without copying addresses.
    /// @return Array-like vector retaining target order and object identities.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::vector<AddressPtr>& getTableElements() { return tableElements; }

    /// Return the optional secondary index start.
    /// @return Index storage address or null.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    AddressPtr getTopIndexAddress() const { return topIndexAddress; }

    /// Return optional secondary byte-index count.
    /// @return Zero when no index was extracted.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::int32_t getIndexLength() const { return indexLen; }

    /// Generate the table label using the original wrap-address operation.
    /// @param offsetLen Pointer-index offset from the original table start.
    /// @return Original AddrTable prefix followed by the formatted address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::string getTableName(std::int32_t offsetLen) const { return std::string(NAME_PREFIX) + topAddress->addWrap(offsetLen * addrSize)->toString(); }

    /// Generate the secondary-index label from the table start.
    /// @param offsetLen Pointer-index offset used by the original label scheme.
    /// @return IndexToAddrTable followed by wrapped table address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::string getIndexName(std::int32_t offsetLen) const { return std::string(INDEX_PREFIX) + topAddress->addWrap(offsetLen * addrSize)->toString(); }

    /// Generate the original element-label prefix, retained although element labeling is commented out upstream.
    /// @param offsetLen Pointer-index offset into this table.
    /// @return AddrTable/address/Element prefix.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::string getElementPrefix(std::int32_t offsetLen) const { return std::string(NAME_PREFIX) + topAddress->addWrap(offsetLen * addrSize)->toString() + "Element"; }

    /// Create a pointer subrange and its secondary index using original defaults.
    /// @param program Receives data definitions.
    /// @param start First pointer index.
    /// @param end Last pointer index inclusive.
    /// @param autoLabel Whether to create original generated labels.
    /// @return Result of the full overload with createIndex=true.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    bool makeTable(Program& program, std::int32_t start, std::int32_t end, bool autoLabel) {
        return makeTable(program, start, end, true, autoLabel);
    }

    /// Define pointer data after checking the entire requested table/index storage for conflicts.
    /// @param program Receives datatype resolution and listing mutations.
    /// @param start First pointer index.
    /// @param end Last pointer index inclusive, clamped exactly as the source.
    /// @param createIndex Whether to create an extracted byte-index tail.
    /// @param autoLabel Whether to label the table and index.
    /// @return False for conflicting non-pointer definitions; insertion failures are swallowed as upstream.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    bool makeTable(Program& program, std::int32_t start, std::int32_t end, bool createIndex, bool autoLabel) {
        if (end > static_cast<std::int32_t>(tableElements.size()) - 1) {
            end = static_cast<std::int32_t>(tableElements.size()) - 1;
        }
        if (end < start) {
            end = start;
        }
        auto len = end - start + 1;
        auto currentAddress = topAddress->addWrap(start * addrSize);
        auto& dtm = program.getDataTypeManager();
        DataTypePtr adt;
        if (shiftedAddr) {
            // Bind compiler pointer width and shift before Program manager resolution.
            adt = std::make_shared<ShiftedAddressDataType>(dtm);
        }
        else if (addrSize == program.getDefaultPointerSize()) {
            adt = std::make_shared<PointerDataType>(DataType::DEFAULT, dtm);
        }
        else {
            adt = std::make_shared<PointerDataType>(DataType::DEFAULT, addrSize, dtm);
        }
        adt = dtm.resolve(adt, nullptr);
        auto newAddress = currentAddress;
        auto& listing = program.getListing();
        auto totalLen = len * addrSize + skipAmount;
        if (createIndex) {
            totalLen += getIndexLength();
        }
        if (!listing.isUndefined(currentAddress, currentAddress->addWrap(totalLen - 1))) {
            for (std::int32_t k = 0; k < totalLen; ++k) {
                auto data = listing.getDataContaining(currentAddress->addWrap(k));
                if (!data || (!(data->isPointer() || Undefined::isUndefined(data->getDataType())) && data->isDefined())) {
                    return false;
                }
            }
        }
        for (std::int32_t j = 0; j < len; ++j) {
            try {
                DataUtilities::createData(program, newAddress, adt, adt->getLength(),
                    DataUtilities::ClearDataMode::CLEAR_ALL_UNDEFINED_CONFLICT_DATA);
            }
            catch (CodeUnitInsertionException const&) {
                // Individual insertion conflicts do not change the source's success result.
            }
            newAddress = newAddress->addWrap(addrSize + skipAmount);
        }
        if (createIndex) {
            createTableIndex(program);
        }
        if (autoLabel) {
            setLabels(program, currentAddress, len, start);
        }
        return true;
    }

    /// Create a switch table while deferring mnemonic references if new code appears.
    /// @param program Receives data, labels, references, code and function-body changes.
    /// @param start_inst Dispatch instruction owning the new mnemonic references.
    /// @param opindex Original operand index; intentionally unused by this Java body.
    /// @param flagNewCode Whether newly found code prevents finalization.
    /// @param monitor Monitor forwarded to disassembly/body repair.
    /// @return True when the table must be revisited after additional code analysis.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    bool createSwitchTable(Program& program, InstructionPtr const& start_inst, std::int32_t opindex,
        bool flagNewCode, TaskMonitor& monitor) {
        auto& listing = program.getListing();
        auto tableSize = getNumberAddressEntries();
        auto tableAddr = getTopAddress();
        std::vector<std::shared_ptr<AddLabelCmd>> switchLabelList;
        std::shared_ptr<AddLabelCmd> tableNameLabel;
        auto const& ftype = start_inst->getFlowType();
        std::string tableName = ftype.isCall() ? "callTable" : "switchTable";
        std::optional<std::string> comment;
        std::string caseName = "case_0x";
        if (isNegativeTable()) {
            tableName = "neg_" + tableName;
            caseName = "case_n0x";
            comment = "This table is a negative switch table,\r\nit indexes from the bottom";
        }
        if (!start_inst->getMnemonicReferences().empty()) {
            return false;
        }
        bool instrBlockExecutable = false;
        auto instrBlock = program.getMemory().getBlock(start_inst->getMinAddress());
        if (instrBlock && instrBlock->isExecute()) {
            instrBlockExecutable = true;
        }
        bool newCodeFound = false;
        auto notInAFunction = !program.getFunctionManager().getFunctionContaining(start_inst->getMinAddress());
        auto tableInProgress = checkTableInProgress(program, tableAddr);
        auto curSymbol = program.getSymbolTable().getPrimarySymbol(tableAddr);
        if (curSymbol && curSymbol->getName().starts_with("Addr")) {
            tableNameLabel = std::make_shared<AddLabelCmd>(tableAddr, tableName, true, SourceType::ANALYSIS);
        }
        else {
            tableNameLabel = std::make_shared<AddLabelCmd>(tableAddr, tableName, true, SourceType::ANALYSIS);
        }
        AddressPtr lastAddress;
        auto ptrDT = program.getDataTypeManager().addDataType(PointerDataType::getPointer(nullptr, addrSize), nullptr);
        for (std::int32_t i = 0; i < tableSize; ++i) {
            auto loc = tableAddr->add(i * addrSize);
            try {
                try {
                    program.getListing().createData(loc, ptrDT, addrSize);
                }
                catch (CodeUnitInsertionException const&) {
                    auto cu = listing.getCodeUnitAt(loc);
                    if (std::dynamic_pointer_cast<Instruction>(cu)) {
                        break;
                    }
                    if (!cu) {
                        ghidra::util::Msg::warn("AddressTable", "Couldn't get data at ");
                        cu = listing.getDefinedDataContaining(loc);
                        if (!cu || std::dynamic_pointer_cast<Instruction>(cu)) {
                            break;
                        }
                        cu = std::dynamic_pointer_cast<Data>(cu)->getPrimitiveAt(static_cast<std::int32_t>(loc->subtract(cu->getMinAddress())));
                        if (!cu) {
                            break;
                        }
                    }
                    if (!std::dynamic_pointer_cast<Data>(cu)->isPointer()) {
                        listing.clearCodeUnits(loc, loc->add(addrSize - 1), false);
                        program.getListing().createData(loc, ptrDT, addrSize);
                    }
                }
            }
            catch (CodeUnitInsertionException const&) {
                // The source continues to the actual data lookup after insertion failure.
            }
            auto data = program.getListing().getDataAt(loc);
            if (!data) {
                continue;
            }
            auto target = std::get<AddressPtr>(data->getValue());
            if (!target) {
                continue;
            }
            auto tableTarget = tableElements[i];
            if (tableTarget && !target->equals(tableTarget)) {
                data->removeValueReference(target);
                data->addValueReference(tableTarget, RefType::DATA);
                target = tableTarget;
            }
            auto thisBlock = program.getMemory().getBlock(target);
            if (lastAddress) {
                try {
                    auto diff = lastAddress->subtract(target);
                    if (diff > 1024 * 128) {
                        break;
                    }
                }
                catch (std::invalid_argument const&) {
                    break;
                }
                auto lastBlock = program.getMemory().getBlock(lastAddress);
                if (!lastBlock || !lastBlock->equals(thisBlock)) {
                    break;
                }
            }
            lastAddress = target;
            if (instrBlockExecutable && thisBlock && !thisBlock->isExecute()) {
                break;
            }
            if (!program.getListing().getInstructionAt(target) || notInAFunction) {
                if (!tableInProgress) {
                    newCodeFound = true;
                }
            }
            if (!flagNewCode || !newCodeFound) {
                if (!ftype.isCall()) {
                    auto lcmd = std::make_shared<AddLabelCmd>(target, caseName + hex(static_cast<std::uint32_t>(i)), true, SourceType::ANALYSIS);
                    switchLabelList.push_back(lcmd);
                }
                start_inst->addMnemonicReference(target, ftype, SourceType::ANALYSIS);
            }
            disassembleTarget(program, target, monitor);
        }
        if (!ftype.isCall()) {
            fixupFunctionBody(program, start_inst, monitor);
        }
        if (getIndexLength() > 0) {
            createTableIndex(program);
        }
        if (comment) {
            program.getListing().setComment(topAddress, CommentType::EOL, *comment);
        }
        if (flagNewCode && newCodeFound) {
            auto refs = start_inst->getMnemonicReferences();
            for (auto const& ref : refs) {
                start_inst->removeMnemonicReference(ref->getToAddress());
            }
            setTableInProgress(program, tableAddr);
            return true;
        }
        clearTableInProgress(program, tableAddr);
        labelTable(program, start_inst, switchLabelList, tableNameLabel);
        return false;
    }

private:
    /// Clear a switch-table breadcrumb without creating an absent property map.
    /// @param program Supplies the named property map.
    /// @param tableAddr Table location to unmark.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    void clearTableInProgress(Program& program, AddressPtr const& tableAddr) {
        auto list = program.getAddressSetPropertyMap(TABLE_IN_PROGRESS_PROPERTY_NAME);
        if (!list) {
            return;
        }
        list->remove(tableAddr, tableAddr);
    }

    /// Create or retrieve the switch-table breadcrumb map and mark one address.
    /// @param program Program owning address properties.
    /// @param tableAddr Table location awaiting additional code.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    void setTableInProgress(Program& program, AddressPtr const& tableAddr) {
        auto list = program.getAddressSetPropertyMap(TABLE_IN_PROGRESS_PROPERTY_NAME);
        if (!list) {
            try {
                list = program.createAddressSetPropertyMap(std::string(TABLE_IN_PROGRESS_PROPERTY_NAME));
            }
            catch (DuplicateNameException const&) {
                list = program.getAddressSetPropertyMap(TABLE_IN_PROGRESS_PROPERTY_NAME);
            }
        }
        if (!list) {
            return;
        }
        list->add(tableAddr, tableAddr);
    }

    /// Read the original switch-table breadcrumb.
    /// @param program Program owning address properties.
    /// @param tableAddr Table location under consideration.
    /// @return True when a previous pass already marked the table as in progress.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    bool checkTableInProgress(Program& program, AddressPtr const& tableAddr) {
        auto list = program.getAddressSetPropertyMap(TABLE_IN_PROGRESS_PROPERTY_NAME);
        if (!list) {
            return false;
        }
        return list->contains(tableAddr);
    }

public:
    /// Label the table, cases and optional index in the original switch namespace.
    /// @param program Receives namespace, label and reference-association mutations.
    /// @param start_inst Dispatch instruction whose operand references are associated.
    /// @param switchLabelList Mutable case/index label commands.
    /// @param tableNameLabel Mutable table-label command, renamed on collisions.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    void labelTable(Program& program, InstructionPtr const& start_inst,
        std::vector<std::shared_ptr<AddLabelCmd>>& switchLabelList, std::shared_ptr<AddLabelCmd> const& tableNameLabel) {
        auto syms = program.getSymbolTable().getSymbols(getTopAddress());
        for (auto const& sym : syms) {
            if (sym->getName(false).starts_with(tableNameLabel->getLabelName())) {
                return;
            }
        }
        std::int64_t tableNumber = 0;
        bool needTableNumber = false;
        bool succeed = false;
        auto oldName = tableNameLabel->getLabelName();
        NamespacePtr space;
        try {
            space = program.getSymbolTable().createNameSpace(nullptr,
                "switch_" + start_inst->getMinAddress()->toString(), SourceType::ANALYSIS);
        }
        catch (DuplicateNameException const&) {
            // The original uses the default namespace after a creation collision.
        }
        catch (InvalidInputException const&) {
            // Invalid namespace input likewise retains default namespace semantics.
        }
        auto oldSym = program.getSymbolTable().getPrimarySymbol(tableNameLabel->getLabelAddr());
        if (oldSym && oldSym->getSource() == SourceType::ANALYSIS && oldSym->getName().starts_with("Addr")) {
            oldSym->deleteSymbol();
        }
        do {
            tableNameLabel->setNamespace(space);
            succeed = tableNameLabel->applyTo(program);
            if (succeed) {
                break;
            }
            ++tableNumber;
            needTableNumber = true;
            tableNameLabel->setLabelName(oldName + "_" + std::to_string(tableNumber));
        } while (tableNumber < 20);
        if (needTableNumber && tableNumber >= 20) {
            tableNumber = topAddress->getOffset();
            tableNameLabel->setLabelName(oldName + "_" + hex(static_cast<std::uint64_t>(tableNumber)));
        }
        auto s = program.getSymbolTable().getGlobalSymbol(tableNameLabel->getLabelName(), tableNameLabel->getLabelAddr());
        for (std::int32_t op = 0; op < start_inst->getNumOperands(); ++op) {
            auto fromRefs = start_inst->getOperandReferences(op);
            for (auto const& fromRef : fromRefs) {
                if (fromRef->getToAddress()->equals(tableNameLabel->getLabelAddr())) {
                    program.getReferenceManager().setAssociation(s, fromRef);
                    break;
                }
            }
        }
        if (getIndexLength() > 0) {
            auto lcmd = std::make_shared<AddLabelCmd>(getTopIndexAddress(), "switchIndex", true, SourceType::ANALYSIS);
            switchLabelList.push_back(lcmd);
        }
        for (auto const& lcmd : switchLabelList) {
            lcmd->setNamespace(space);
            if (needTableNumber) {
                lcmd->setLabelName(lcmd->getLabelName() + "_" + hex(static_cast<std::uint64_t>(tableNumber)));
            }
            oldSym = program.getSymbolTable().getPrimarySymbol(lcmd->getLabelAddr());
            if (oldSym && oldSym->getSource() == SourceType::ANALYSIS && oldSym->getName().starts_with("Addr")) {
                oldSym->deleteSymbol();
            }
            lcmd->applyTo(program);
        }
    }

    /// Expand a dispatching function to include discovered switch flow and table data.
    /// @param program Supplies functions and function-body computation commands.
    /// @param start_inst Dispatch instruction; call tables deliberately do not expand bodies.
    /// @param monitor Monitor used by the original overlap-recovery computation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    void fixupFunctionBody(Program& program, InstructionPtr const& start_inst, TaskMonitor& monitor) {
        auto func = program.getFunctionManager().getFunctionContaining(start_inst->getMinAddress());
        if (!func) {
            return;
        }
        if (start_inst->getFlowType().isCall()) {
            return;
        }
        AddressSet oldBody(func->getBody());
        auto entryPoint = func->getEntryPoint();
        std::optional<AddressSet> funcBody;
        try {
            funcBody = CreateFunctionCmd::getFunctionBody(program, entryPoint);
            funcBody = funcBody->unionSet(oldBody);
            auto body = funcBody->unionSet(getTableBody());
            auto fiter = program.getFunctionManager().getFunctionsOverlapping(*funcBody);
            while (fiter.hasNext()) {
                auto function = fiter.next();
                if (function->getEntryPoint()->equals(func->getEntryPoint())) {
                    continue;
                }
                body = body.subtract(function->getBody());
            }
            if (!oldBody.hasSameAddresses(body)) {
                func->setBody(body);
            }
        }
        catch (OverlappingFunctionException const&) {
            try {
                funcBody = CreateFunctionCmd::getFunctionBody(monitor, program, entryPoint);
                funcBody = funcBody->unionSet(oldBody);
                auto body = funcBody->unionSet(getTableBody());
                if (!oldBody.hasSameAddresses(body)) {
                    func->setBody(body);
                }
            }
            catch (OverlappingFunctionException const&) {
                try {
                    // funcBody was assigned before setBody can report overlap in the source.
                    func->setBody(*funcBody);
                }
                catch (OverlappingFunctionException const&) {
                    // The original gives up after all three overlap-repair variants.
                }
            }
        }
    }

    /// Define the optional secondary index as an array of bytes.
    /// @param program Receives the index data definition; insertion conflicts are ignored upstream.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    void createTableIndex(Program& program) {
        auto& listing = program.getListing();
        if (getTopIndexAddress()) {
            auto bdt = std::make_shared<ByteDataType>();
            auto arraydt = std::make_shared<ArrayDataType>(bdt, getIndexLength(), bdt->getLength());
            try {
                listing.createData(getTopIndexAddress(), arraydt, getIndexLength());
            }
            catch (CodeUnitInsertionException const&) {
                // Original behavior retains an overlapping existing definition.
            }
        }
    }

    /// Test all remaining targets as code, retaining the source's double-count behavior.
    /// @param program Supplies executable ranges and pseudo-disassembly.
    /// @param offset First target index to examine.
    /// @return True exactly when accumulated candidates equal the remaining pointer count.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    bool isFunctionTable(Program& program, std::int32_t offset) {
        PseudoDisassembler pdis(program);
        std::vector<AddressPtr> disassembleList;
        auto execSet = getExecuteSet(program.getMemory());
        for (std::int32_t j = offset; j < static_cast<std::int32_t>(tableElements.size()); ++j) {
            auto testAddr = tableElements[j];
            if (!testAddr) {
                return false;
            }
            if (execSet && !execSet->contains(testAddr)) {
                return false;
            }
            if (pdis.isValidCode(testAddr)) {
                disassembleList.push_back(testAddr);
            }
            if (tableContains(testAddr)) {
                disassembleList.push_back(testAddr);
            }
        }
        if (disassembleList.size() == tableElements.size() - offset) {
            return true;
        }
        return false;
    }

    /// Collect plausible code entry targets without creating functions.
    /// @param program Supplies executable ranges, definitions and pseudo-disassembly.
    /// @param offset First target index to examine.
    /// @return Present list, possibly empty; optional form preserves Java caller null checks.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::optional<std::vector<AddressPtr>> getFunctionEntries(Program& program, std::int32_t offset) {
        PseudoDisassembler pdis(program);
        std::vector<AddressPtr> disassembleList;
        auto execSet = getExecuteSet(program.getMemory());
        auto& listing = program.getListing();
        for (std::int32_t j = offset; j < static_cast<std::int32_t>(tableElements.size()); ++j) {
            auto testAddr = tableElements[j];
            if (!testAddr) {
                return disassembleList;
            }
            if (execSet && !execSet->contains(testAddr)) {
                continue;
            }
            auto instr = listing.getInstructionContaining(testAddr);
            if (instr) {
                if (instr->getMinAddress()->equals(testAddr)) {
                    disassembleList.push_back(testAddr);
                }
                continue;
            }
            if (listing.getDefinedDataContaining(testAddr)) {
                continue;
            }
            if (pdis.isValidCode(testAddr)) {
                disassembleList.push_back(testAddr);
                continue;
            }
        }
        return disassembleList;
    }

private:
    /// Gather executable memory or return Java null when no block is executable.
    /// @param memory Memory whose blocks are traversed in source order.
    /// @return Executable address set, or absent to mean no execute restriction.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::optional<AddressSet> getExecuteSet(Memory& memory) {
        AddressSet set;
        auto blocks = memory.getBlocks();
        for (auto const& block : blocks) {
            if (block->isExecute()) {
                set.addRange(block->getStart(), block->getEnd());
            }
        }
        return set.isEmpty() ? std::nullopt : std::optional<AddressSet>(std::move(set));
    }

public:
    /// Propagate dispatch context and disassemble every undefined table target.
    /// @param program Receives context and instruction mutations.
    /// @param instr Dispatch instruction supplying the base-context register value.
    /// @param monitor Monitor forwarded to target disassembly.
    /// @return True if at least one target produced new instructions.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    bool disassemble(Program& program, InstructionPtr const& instr, TaskMonitor& monitor) {
        auto& programContext = program.getProgramContext();
        auto baseContextRegister = programContext.getBaseContextRegister();
        RegisterValuePtr switchContext;
        if (baseContextRegister) {
            switchContext = programContext.getRegisterValue(baseContextRegister, instr->getMinAddress());
        }
        auto& listing = program.getListing();
        bool gotNewCode = false;
        for (auto const& tableElement : tableElements) {
            auto caseStart = tableElement;
            if (!listing.getUndefinedDataAt(caseStart)) {
                continue;
            }
            if (switchContext) {
                try {
                    auto curContext = programContext.getRegisterValue(baseContextRegister, caseStart);
                    if (curContext) {
                        curContext = curContext->combineValues(switchContext);
                        programContext.setRegisterValue(caseStart, caseStart, curContext);
                    }
                    else {
                        programContext.setRegisterValue(caseStart, caseStart, switchContext);
                    }
                }
                catch (ContextChangeException const&) {
                    // Conflicting already committed context wins exactly as upstream.
                    continue;
                }
            }
            gotNewCode |= !disassembleTarget(program, caseStart, monitor).isEmpty();
        }
        return gotNewCode;
    }

private:
    /// Execute one target disassembly with the processor's target-specific mode context.
    /// @param program Receives disassembled instructions.
    /// @param target Raw pointer target; DisassembleCommand performs alignment.
    /// @param monitor Progress/cancellation monitor forwarded to the command.
    /// @return Address set actually disassembled by the command.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    AddressSet disassembleTarget(Program& program, AddressPtr const& target, TaskMonitor& monitor) {
        auto regContext = PseudoDisassembler::getTargetContextRegisterValueForDisassembly(program, target);
        DisassembleCommand cmd(target, nullptr, true);
        cmd.setInitialContext(regContext);
        cmd.applyTo(program, monitor);
        return cmd.getDisassembledAddressSet();
    }

    /// Test the original inclusive range, which extends one byte beyond reported length.
    /// @param testAddr Potential target pointing into this table.
    /// @return True when inside the source's top-through-top+length range.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    bool tableContains(AddressPtr const& testAddr) {
        auto end = topAddress->add(getByteLength());
        AddressRangeImpl range(topAddress, end);
        return range.contains(testAddr);
    }

    /// Apply original generated table/index labels without overwriting unrelated names.
    /// @param program Supplies symbol mutations.
    /// @param currentAddress First pointer location of the created subrange.
    /// @param len Number of created pointers; original element-labeling loop is commented out.
    /// @param offset Pointer-index offset used for generated labels.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    void setLabels(Program& program, AddressPtr const& currentAddress, std::int32_t len, std::int32_t offset) {
        auto& symbolTable = program.getSymbolTable();
        try {
            auto sym = symbolTable.getPrimarySymbol(currentAddress);
            if (!sym || sym->isDynamic()) {
                symbolTable.createLabel(currentAddress, getTableName(offset), SourceType::ANALYSIS);
            }
            else {
                if (sym->getName().starts_with("AddrTable")) {
                    sym->setName(getTableName(offset), SourceType::ANALYSIS);
                }
            }
            if (getTopIndexAddress()) {
                auto indexSym = symbolTable.getPrimarySymbol(getTopIndexAddress());
                if (!indexSym || indexSym->isDynamic()) {
                    symbolTable.createLabel(getTopIndexAddress(), getIndexName(offset), SourceType::ANALYSIS);
                }
                else {
                    if (indexSym->getName().starts_with("Index")) {
                        indexSym->setName(getIndexName(offset), SourceType::ANALYSIS);
                    }
                }
            }
        }
        catch (DuplicateNameException const&) {
            // Original label creation is best effort on namespace collisions.
        }
        catch (InvalidInputException const&) {
            // The source also ignores invalid generated-label input.
        }
    }

public:
    /// Build the original diagnostic byte/string description for the first target.
    /// @param memory Memory from which target bytes and string value are read.
    /// @return Diagnostic string, or empty when the buffer address is out of bounds.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::string getTableTypeString(Memory& memory) {
        auto addr = tableElements.at(0);
        DumbMemBufferImpl memBuf(memory, addr);
        StringDataType sdt;
        std::string str;
        try {
            auto byteCode = getByteCodeString(memBuf, nullptr, nullptr, addrSize);
            auto value = sdt.getValue(memBuf, ghidra::docking::settings::SettingsImpl::NO_SETTINGS, addrSize);
            // Java's String return is carried as the string alternative in DataTypeValue.
            str = std::move(byteCode) + " (" + std::get<std::string>(value) + ")";
        }
        catch (AddressOutOfBoundsException const&) {
            str = "";
        }
        return str;
    }

private:
    /// Render signed Java byte reads as two hexadecimal digits with space separators.
    /// @param memBuf Target memory buffer.
    /// @param object Original unused compatibility argument.
    /// @param object2 Second original unused compatibility argument.
    /// @param length Number of bytes to render; inaccessible bytes render as 00.
    /// @return Source-compatible lowercase byte string.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    std::string getByteCodeString(DumbMemBufferImpl& memBuf, std::nullptr_t object,
        std::nullptr_t object2, std::int32_t length) {
        std::string bytes;
        for (std::int32_t ii = 0; ii < length; ++ii) {
            if (ii != 0) {
                bytes += " ";
            }
            std::string hexValue;
            try {
                hexValue = hex(static_cast<std::uint32_t>(static_cast<std::int32_t>(memBuf.getByte(ii))));
            }
            catch (MemoryAccessException const&) {
                hexValue = "00";
            }
            if (hexValue.size() == 1) {
                bytes += "0";
            }
            if (hexValue.size() > 2) {
                bytes += hexValue.substr(hexValue.size() - 2);
            }
            else {
                bytes += hexValue;
            }
        }
        return bytes;
    }

public:
    /// Extract a pointer table using source default shifted-address handling and no index search.
    /// @param program Supplies memory, definitions, references and relocations.
    /// @param topAddr Candidate first pointer location.
    /// @param monitor Cancellation monitor; cancellation ends extraction without throwing upstream.
    /// @param checkExisting Whether to reject existing definition collisions.
    /// @param minimumTableSize Minimum accepted pointer count.
    /// @param alignment Required table and target alignment.
    /// @param skipAmount Bytes skipped between pointers.
    /// @param minAddressOffset Minimum positive pointer value.
    /// @param useRelocationTable Whether relocatable-program pointers require relocation entries.
    /// @return Extracted descriptor or null when rejected.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    static std::shared_ptr<AddressTable> getEntry(Program& program, AddressPtr const& topAddr, TaskMonitor& monitor,
        bool checkExisting, std::int32_t minimumTableSize, std::int32_t alignment, std::int32_t skipAmount,
        std::int64_t minAddressOffset, bool useRelocationTable) {
        return getEntry(program, topAddr, monitor, checkExisting, minimumTableSize, alignment, skipAmount,
            minAddressOffset, true, false, useRelocationTable);
    }

    /// Extract all valid pointers and the optional secondary byte-index tail.
    /// @param program Supplies the original Program services used by each source branch.
    /// @param topAddr Candidate first pointer-storage location.
    /// @param monitor Cancellation monitor, observed by the extraction-loop guard.
    /// @param checkExisting Whether target/storage collisions restrict the table.
    /// @param minimumTableSize Minimum accepted consecutive pointer count.
    /// @param alignment Required alignment, normalized exactly as the Java body.
    /// @param skipAmount Bytes skipped after each pointer.
    /// @param minAddressOffset Minimum positive pointer value.
    /// @param useShiftedAddressesIfNecessary Whether data-organization pointer shift is honored.
    /// @param checkForIndex Whether a byte index is searched after small tables.
    /// @param useRelocationTable Whether relocation-guided validation is enabled.
    /// @return Table descriptor with original target order, or null for every rejected case.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    static std::shared_ptr<AddressTable> getEntry(Program& program, AddressPtr const& topAddr, TaskMonitor& monitor,
        bool checkExisting, std::int32_t minimumTableSize, std::int32_t alignment, std::int32_t skipAmount,
        std::int64_t minAddressOffset, bool useShiftedAddressesIfNecessary, bool checkForIndex, bool useRelocationTable) {
        auto& memory = program.getMemory();
        auto& listing = program.getListing();
        std::int32_t addressShiftAmount;
        bool shiftedAddresses;
        if (useShiftedAddressesIfNecessary) {
            addressShiftAmount = program.getDataTypeManager().getDataOrganization().getPointerShift();
            shiftedAddresses = addressShiftAmount != 0;
        }
        else {
            shiftedAddresses = false;
            addressShiftAmount = 0;
        }
        auto langAlignment = program.getLanguage().getInstructionAlignment();
        if (alignment < 1 && langAlignment != 1) {
            alignment = langAlignment;
        }
        if (alignment < 1 || alignment > 8) {
            alignment = 1;
        }
        if (topAddr->getOffset() % alignment != 0) {
            return nullptr;
        }
        auto range = memory.getRangeContaining(topAddr);
        if (!range) {
            return nullptr;
        }
        std::vector<AddressPtr> arrayElements;
        JavaHashSet<AddressPtr> arrayEntries;
        std::int32_t count = 0;
        auto currentAddr = topAddr;
        auto addrSize = program.getDefaultPointerSize();
        AddressSet pointerSet;
        while (!monitor.isCancelled() && range->contains(currentAddr)) {
            try {
                std::int64_t addrLong = 0;
                if (addrSize == 3) {
                    auto addrInt = memory.getInt(currentAddr);
                    addrLong = static_cast<std::uint32_t>(addrInt);
                }
                if (addrSize == 4) {
                    auto addrInt = memory.getInt(currentAddr);
                    if (shiftedAddresses) {
                        // Java int shifts mask distance to five bits before zero-extension.
                        addrLong = static_cast<std::uint32_t>(addrInt) << (static_cast<std::uint32_t>(addressShiftAmount) & 31U);
                    }
                    else {
                        addrLong = static_cast<std::uint32_t>(addrInt);
                    }
                }
                else if (addrSize == 8) {
                    addrLong = memory.getLong(currentAddr);
                }
                auto testAddr = currentAddr->getNewAddress(addrLong);
                if (testAddr->equals(Address::NO_ADDRESS)) {
                    break;
                }
                if (addrLong > 0 && addrLong < minAddressOffset) {
                    break;
                }
                if (addrLong == 0) {
                    break;
                }
                if (testAddr->getOffset() % alignment != 0) {
                    break;
                }
                if (!memory.contains(testAddr)) {
                    break;
                }
                if (useRelocationTable && !isValidRelocationAddress(program, currentAddr)) {
                    break;
                }
                if (count > 1 && program.getReferenceManager().getReferenceCountTo(currentAddr) > 0) {
                    break;
                }
                if (checkExisting && checkForCollisionAtTarget(program, testAddr)) {
                    break;
                }
                arrayElements.push_back(testAddr);
                arrayEntries.add(currentAddr);
                pointerSet.add(currentAddr, currentAddr->add(addrSize - 1));
                currentAddr = currentAddr->add(addrSize + skipAmount);
                ++count;
            }
            catch (MemoryAccessException const&) {
                break;
            }
            catch (AddressOutOfBoundsException const&) {
                break;
            }
        }
        if (count < minimumTableSize) {
            return nullptr;
        }
        AddressPtr nextSymAddr;
        try {
            auto addrIter = program.getReferenceManager().getReferenceDestinationIterator(topAddr->add(1), true);
            nextSymAddr = addrIter.next();
        }
        catch (AddressOutOfBoundsException const&) {
            // No next symbol address is available at the end of the address space.
        }
        auto endAddr = topAddr->add(count * (addrSize + skipAmount));
        if (nextSymAddr && nextSymAddr->compareTo(endAddr) < 0) {
            count = static_cast<std::int32_t>(nextSymAddr->subtract(topAddr) / (addrSize + skipAmount));
        }
        if (count < minimumTableSize) {
            return nullptr;
        }
        if (checkExisting) {
            auto codeUnitContaining = listing.getCodeUnitContaining(topAddr);
            if (codeUnitContaining) {
                if (!codeUnitContaining->getMinAddress()->equals(topAddr)) {
                    return nullptr;
                }
                if (std::dynamic_pointer_cast<Instruction>(codeUnitContaining)) {
                    return nullptr;
                }
            }
            auto instructionAfter = listing.getInstructionAfter(topAddr);
            endAddr = topAddr->add(count * (addrSize + skipAmount));
            if (instructionAfter) {
                auto iAddr = instructionAfter->getMinAddress();
                if (iAddr->compareTo(endAddr) < 0) {
                    count = static_cast<std::int32_t>(iAddr->subtract(topAddr) / (addrSize + skipAmount));
                }
            }
            if (count < minimumTableSize) {
                return nullptr;
            }
            endAddr = topAddr->add(count * (addrSize + skipAmount) - 1);
            auto definedData = listing.getDefinedData(topAddr, true);
            while (definedData.hasNext()) {
                auto data = definedData.next();
                auto dataAddr = data->getMinAddress();
                if (dataAddr->compareTo(endAddr) > 0) {
                    break;
                }
                if (arrayEntries.contains(dataAddr)) {
                    if (data->isPointer()) {
                        continue;
                    }
                }
                if (Undefined::isUndefined(data->getDataType())) {
                    continue;
                }
                if (pointerSet.intersects(dataAddr, data->getMaxAddress())) {
                    count = static_cast<std::int32_t>(dataAddr->subtract(topAddr) / (addrSize + skipAmount));
                    break;
                }
            }
        }
        if (count < minimumTableSize) {
            return nullptr;
        }
        currentAddr = topAddr->add(count * (addrSize + skipAmount));
        std::vector<AddressPtr> extractedElements(arrayElements.begin(), arrayElements.begin() + count);
        arrayElements.clear();
        if (checkForIndex && count < 128) {
            auto topIndexAddr = currentAddr;
            std::int64_t maxIndexSize = 100000;
            for (auto const& tableElement : extractedElements) {
                auto temp = tableElement->subtract(topIndexAddr);
                if (temp < 0) {
                    auto block = memory.getBlock(topIndexAddr);
                    if (!block) {
                        temp = 0;
                    }
                    else {
                        temp = block->getEnd()->subtract(topIndexAddr);
                    }
                }
                if (temp < maxIndexSize) {
                    maxIndexSize = temp;
                }
            }
            std::int32_t numIndexBytes = 0;
            std::int32_t numZeroBytes = 0;
            bool isIndex = true;
            if (maxIndexSize == 0) {
                isIndex = false;
            }
            while (isIndex && numIndexBytes < maxIndexSize) {
                std::int8_t b;
                try {
                    b = memory.getByte(currentAddr);
                }
                catch (MemoryAccessException const&) {
                    break;
                }
                if (b >= 0 && b < count) {
                    ++numIndexBytes;
                    if (b == 0) {
                        ++numZeroBytes;
                    }
                }
                else {
                    isIndex = false;
                }
                currentAddr = currentAddr->next();
            }
            if (numIndexBytes >= count && numZeroBytes < numIndexBytes && numZeroBytes < 100) {
                return std::make_shared<AddressTable>(topAddr, std::move(extractedElements), topIndexAddr,
                    numIndexBytes, addrSize, skipAmount, shiftedAddresses);
            }
        }
        return std::make_shared<AddressTable>(topAddr, std::move(extractedElements), nullptr, 0, addrSize, skipAmount, shiftedAddresses);
    }

private:
    /// Reject pointer targets inconsistent with existing code or enclosing function flow.
    /// @param program Supplies target instruction, function and incoming references.
    /// @param testAddr Extracted target address.
    /// @return True when the source considers the target an incompatible pointer destination.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    static bool checkForCollisionAtTarget(Program& program, AddressPtr const& testAddr) {
        auto allowOffcutCode = PseudoDisassembler::hasLowBitCodeModeInAddrValues(program);
        auto instr = program.getListing().getInstructionContaining(testAddr);
        if (!instr) {
            return false;
        }
        if (isOffcutReference(testAddr, instr->getMinAddress(), allowOffcutCode)) {
            return true;
        }
        if (instr->getFallFrom()) {
            return true;
        }
        auto func = program.getFunctionManager().getFunctionContaining(testAddr);
        if (func && isOffcutReference(testAddr, func->getEntryPoint(), allowOffcutCode)) {
            auto referencesTo = program.getReferenceManager().getReferencesTo(testAddr);
            while (referencesTo.hasNext()) {
                auto reference = referencesTo.next();
                auto const& referenceType = reference->getReferenceType();
                if (referenceType.isData()) {
                    return false;
                }
                if (referenceType.isJump() && !referenceType.isComputed()) {
                    return false;
                }
            }
            return true;
        }
        return false;
    }

    /// Preserve the source's low-bit offcut comparison direction.
    /// @param testAddr Referenced pointer target.
    /// @param target Existing instruction/function start.
    /// @param processorUsesLowBitForCode Whether one-byte mode-bit offcuts are accepted.
    /// @return False for equal targets or the exact accepted successor relationship.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    static bool isOffcutReference(AddressPtr const& testAddr, AddressPtr const& target, bool processorUsesLowBitForCode) {
        if (testAddr->equals(target)) {
            return false;
        }
        if (processorUsesLowBitForCode && target->isSuccessor(testAddr)) {
            return false;
        }
        return true;
    }

public:
    /// Calculate the original independent-random-pointer run threshold.
    /// @param program Supplies non-overlay memory sizes and default-compiler pointer width.
    /// @param oneInNumberOfCases Desired reciprocal false-positive probability.
    /// @return Java int conversion of the logarithmic run length, or TOO_MANY_ENTRIES.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    static std::int32_t getThresholdRunOfValidPointers(Program& program, std::int64_t oneInNumberOfCases) {
        auto blocks = program.getMemory().getBlocks();
        double byteCount = 0;
        for (auto const& memoryBlock : blocks) {
            if (memoryBlock->getStart()->getAddressSpace().isOverlaySpace()) {
                continue;
            }
            byteCount += static_cast<double>(memoryBlock->getSize());
        }
        auto bitSize = static_cast<double>(program.getLanguage().getDefaultCompilerSpec().getDataOrganization().getPointerSize() * 8);
        auto byteSize = std::ceil(std::pow(2.0, bitSize));
        if (byteCount >= byteSize) {
            return TOO_MANY_ENTRIES;
        }
        auto threshold = 1.0 / static_cast<double>(oneInNumberOfCases);
        auto numberInRowNeeded = std::ceil(std::log(threshold) / std::log(byteCount / byteSize));
        // Java floating-to-int conversion saturates and maps NaN to zero.
        if (std::isnan(numberInRowNeeded)) return 0;
        if (numberInRowNeeded >= std::numeric_limits<std::int32_t>::max()) return std::numeric_limits<std::int32_t>::max();
        if (numberInRowNeeded <= std::numeric_limits<std::int32_t>::min()) return std::numeric_limits<std::int32_t>::min();
        return static_cast<std::int32_t>(numberInRowNeeded);
    }

private:
    /// Apply relocation guidance only when the program is relocatable and has relocation entries.
    /// @param program Supplies relocation-table policy and membership.
    /// @param target Pointer-storage address, not the referenced destination.
    /// @return False only when an applicable nonempty relocation table lacks target.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    static bool isValidRelocationAddress(Program& program, AddressPtr const& target) {
        auto& relocationTable = program.getRelocationTable();
        if (relocationTable.isRelocatable()) {
            if (relocationTable.getSize() != 0 && !relocationTable.hasRelocation(target)) {
                return false;
            }
        }
        return true;
    }

public:
    /// Build the source's address ranges for table storage and optional index.
    /// @return Independent inclusive address set; source getByteLength semantics are retained.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    AddressSet getTableBody() const {
        AddressSet set;
        set.addRange(topAddress, topAddress->add(getByteLength() - 1));
        if (topIndexAddress) {
            set.addRange(topIndexAddress, topIndexAddress->add(indexLen - 1));
        }
        return set;
    }

    /// Select negative switch-labeling behavior without changing target order.
    /// @param isNegative Whether indices proceed from the table's bottom.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    void setNegativeTable(bool isNegative) { negativeTable = isNegative; }

    /// Read the original negative-table descriptor flag.
    /// @return True when negative indexing was selected.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    bool isNegativeTable() const { return negativeTable; }

    /// Replace one extracted target, silently ignoring an out-of-range index upstream.
    /// @param i Zero-based target index.
    /// @param address Replacement target, including a possible null address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    void changeEntry(std::int32_t i, AddressPtr address) {
        if (i < 0 || i >= static_cast<std::int32_t>(tableElements.size())) {
            return;
        }
        tableElements[i] = std::move(address);
    }

    /// Copy the requested prefix with original Java array bounds failure semantics.
    /// @param tableLen Requested nonnegative prefix count, no greater than current target count.
    /// @throws std::out_of_range When the Java allocation/copy would reject the length.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    void truncate(std::int32_t tableLen) {
        if (tableLen < 0 || tableLen > static_cast<std::int32_t>(tableElements.size())) {
            throw std::out_of_range("AddressTable.truncate array length is out of bounds");
        }
        std::vector<AddressPtr> newTable(tableElements.begin(), tableElements.begin() + tableLen);
        tableElements = std::move(newTable);
    }
};
}
