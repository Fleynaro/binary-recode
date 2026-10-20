// Module purpose: implement code-unit storage over PE bytes for the NEW analyzer runtime.
// Instruction starts, defined data and synthetic one-byte undefined units share one ordered address inventory;
// every insertion checks complete inclusive ranges so disassembly cannot silently overlap existing program state.
export module analyzers_new.runtime:InMemoryListing;
import std;
import analyzers_new.model;
import analyzers_new.CodeUnitInsertionException;

export namespace ghidra::program::model::listing {

/// Data unit backed by a retained type and Program memory range.
class InMemoryData final : public Data, public std::enable_shared_from_this<InMemoryData> {
    /// Owner providing memory and reference queries.
    Program* program_;
    /// Stable byte start and actual listing-unit width.
    address::AddressPtr address_;
    int length_;
    /// Source type identity defining representation/components.
    data::DataTypePtr type_;
    /// Loader-resolved external value overrides the raw IAT thunk bytes for imported pointer data.
    address::AddressPtr importedTarget_;
    /// False only for Listing-created explicit data definitions.
    bool defined_;
    /// Instance setting values preserve source nullable categories.
    std::map<std::string, ghidra::docking::settings::SettingsValue, std::less<>> settings_;

public:
    /// Construct one data unit after Listing verifies containment and overlap.
    /// @param program Owning Program. @param address Unit start. @param type Retained source datatype.
    /// @param length Positive actual stored width. @param defined Explicit definition flag.
    InMemoryData(Program& program, address::AddressPtr address, data::DataTypePtr type, int length, bool defined)
        : program_(&program), address_(std::move(address)), length_(length), type_(std::move(type)), defined_(defined) {
        if (!address_ || !type_ || length_ <= 0) throw std::invalid_argument("Data unit requires an address, type and positive length");
    }
    /// Return data type.
    /// @return Exact stored type identity.
    data::DataTypePtr getDataType() const override { return type_; }
    /// Return typedef-unwrapped type; typedefs are not synthesized in this runtime.
    /// @return Stored type identity.
    data::DataTypePtr getBaseDataType() const override { return type_; }
    /// Report source definition state.
    /// @return False for synthetic undefined bytes.
    bool isDefined() const override { return defined_; }
    /// Classify pointers by Ghidra pointer model type.
    /// @return True only when source type is a Pointer.
    bool isPointer() const override { return dynamic_cast<data::Pointer*>(type_.get()) != nullptr; }
    /// Classify arrays by source model type identity.
    /// @return True only for Array types.
    bool isArray() const override { return dynamic_cast<data::Array*>(type_.get()) != nullptr; }
    /// Decode supported common PE scalar/string values without host ABI dependence.
    /// @return Original address/scalar/text variant; unsupported custom datatypes fail explicitly.
    data::DataTypeValue getValue() const override {
        if (isPointer() && importedTarget_) return importedTarget_;
        const auto display = type_->getDisplayName();
        if (display.find("string") != std::string::npos || display.find("String") != std::string::npos ||
            display.find("Unicode") != std::string::npos || display.find("unicode") != std::string::npos) {
            std::vector<std::int8_t> bytes(static_cast<std::size_t>(length_));
            const auto read = program_->getMemory().getBytes(address_, bytes);
            std::string text;
            const bool wide = display.find("Unicode") != std::string::npos || display.find("unicode") != std::string::npos;
            // PE resource PascalUnicode stores a WORD character count before its UTF-16 contents.
            const int contentOffset = display == "PascalUnicode" ? 2 : 0;
            for (int index = contentOffset; index < read;) {
                const auto low = std::uint8_t(bytes[std::size_t(index++)]);
                if (low == 0 && !wide) break;
                if (!wide) { text.push_back(static_cast<char>(low)); continue; }
                if (index >= read) break;
                const auto high = std::uint8_t(bytes[std::size_t(index++)]);
                const auto code = std::uint16_t(low | (std::uint16_t(high) << 8));
                if (code == 0) break;
                if (code < 0x80) text.push_back(static_cast<char>(code));
                else if (code < 0x800) {
                    text.push_back(static_cast<char>(0xc0 | (code >> 6)));
                    text.push_back(static_cast<char>(0x80 | (code & 0x3f)));
                } else {
                    text.push_back(static_cast<char>(0xe0 | (code >> 12)));
                    text.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3f)));
                    text.push_back(static_cast<char>(0x80 | (code & 0x3f)));
                }
            }
            return text;
        }
        if (length_ > 8) throw std::logic_error("Value decoding for this aggregate datatype is not supported");
        std::array<std::int8_t, 8> bytes{};
        const auto read = program_->getMemory().getBytes(address_, std::span(bytes).first(std::size_t(length_)));
        if (read != length_) throw ghidra::program::model::mem::MemoryAccessException("Data value read did not cover the complete unit");
        std::uint64_t bits{};
        for (int index = 0; index < read; ++index)
            bits |= std::uint64_t(std::uint8_t(bytes[std::size_t(index)])) << (index * 8);
        if (isPointer()) {
            return program_->getAddressFactory().getDefaultAddressSpace().getAddress(std::bit_cast<std::int64_t>(bits));
        }
        return scalar::Scalar(read * 8, std::bit_cast<std::int64_t>(bits), false);
    }
    /// Bind a loader-resolved import target while retaining the real pointer-sized IAT storage unit.
    /// @param target External-space address associated with the PE import descriptor.
    void setImportedValueTarget(const address::AddressPtr& target) {
        if (!isPointer() || !target || !target->isExternalAddress())
            throw std::invalid_argument("Imported pointer value requires a pointer data unit and external target");
        importedTarget_ = target;
    }
    /// Add a user-defined reference attached to the source data value operand.
    /// @param refAddr Non-null destination address.
    /// @param type Exact reference semantic type.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/DataDB.java (addValueReference)
    void addValueReference(const address::AddressPtr& refAddr, const symbol::RefType& type) override {
        program_->getReferenceManager().addMemoryReference(address_, refAddr, type,
            symbol::SourceType::USER_DEFINED, 0);
    }
    /// Remove only a matching reference attached to the source data value operand.
    /// @param refAddr Destination address to remove.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/DataDB.java (removeValueReference)
    void removeValueReference(const address::AddressPtr& refAddr) override {
        if (auto reference = program_->getReferenceManager().getReference(address_, refAddr, 0))
            program_->getReferenceManager().deleteReference(reference);
    }
    /// Return array component count.
    /// @return Exact declared element count or zero for scalar data.
    int getNumComponents() const override {
        if (const auto* array = dynamic_cast<const data::Array*>(type_.get())) return array->getNumElements();
        return 0;
    }
    /// Materialize one source component view.
    /// @param index Zero-based source component.
    /// @return Component view or null for a scalar/out-of-range component.
    DataPtr getComponent(int index) const override {
        const auto* array = dynamic_cast<const data::Array*>(type_.get());
        if (!array || index < 0 || index >= array->getNumElements()) return nullptr;
        const auto elementLength = array->getElementLength();
        if (elementLength <= 0 || std::int64_t(index) * elementLength >= length_) return nullptr;
        return std::make_shared<InMemoryData>(*program_, address_->add(std::int64_t(index) * elementLength),
                                               array->getDataType(), elementLength, defined_);
    }
    /// Root code units have no parent aggregate.
    /// @return Null for a top-level data unit.
    DataPtr getParent() const override { return nullptr; }
    /// Find a primitive array element at a byte offset.
    /// @param offset Unit-relative byte offset.
    /// @return This primitive, an array leaf, or null for an invalid offset.
    DataPtr getPrimitiveAt(int offset) const override {
        if (offset < 0 || offset >= length_) return nullptr;
        if (!isArray()) return std::const_pointer_cast<InMemoryData>(shared_from_this());
        const auto* array = dynamic_cast<const data::Array*>(type_.get());
        const int stride = array->getElementLength();
        if (stride <= 0) throw std::logic_error("Array element length is not positive");
        auto component = getComponent(offset / stride);
        return component ? component->getPrimitiveAt(offset % stride) : nullptr;
    }
    /// Return start address.
    /// @return Stable unit start.
    address::AddressPtr getAddress() const override { return address_; }
    /// Return inclusive minimum.
    /// @return Stable unit start.
    address::AddressPtr getMinAddress() const override { return address_; }
    /// Return inclusive maximum without crossing address spaces.
    /// @return Last byte of this data unit.
    address::AddressPtr getMaxAddress() const override { return address_->addNoWrap(length_ - 1); }
    /// Return actual stored width.
    /// @return Positive byte count.
    int getLength() const override { return length_; }
    /// Return owner.
    /// @return Program retaining this data unit.
    Program& getProgram() const override { return *program_; }
    /// Return outgoing references.
    /// @return Manager-order edge snapshot.
    std::vector<symbol::ReferencePtr> getReferencesFrom() const override { return program_->getReferenceManager().getReferencesFrom(address_); }
    /// Iterate incoming references.
    /// @return Manager cursor.
    symbol::ReferenceIterator getReferenceIteratorTo() const override { return program_->getReferenceManager().getReferencesTo(address_); }
    /// Use type display name for data listing display.
    /// @return Source datatype text.
    std::string getMnemonicString() const override { return type_->getDisplayName(); }
    /// Test byte membership.
    /// @param addr Candidate. @return Inclusive same-space membership.
    bool contains(const address::AddressPtr& addr) const override {
        return addr && addr->hasSameAddressSpace(address_) && addr->compareTo(address_) >= 0 && addr->compareTo(getMaxAddress()) <= 0;
    }
    /// Resolve the data value as source operand zero when it is an address value.
    /// @param opIndex Source operand; data exposes only slot zero.
    /// @return Pointer/external address value or null for scalar/text/nonzero operands.
    address::AddressPtr getAddress(int opIndex) const override {
        if (opIndex != 0) return nullptr;
        const auto value = getValue();
        if (const auto* target = std::get_if<address::AddressPtr>(&value)) return *target;
        return nullptr;
    }
    /// Return mnemonic references.
    /// @return Manager-filtered mnemonic edges.
    std::vector<symbol::ReferencePtr> getMnemonicReferences() const override { return program_->getReferenceManager().getReferencesFrom(address_, listing::CodeUnit::MNEMONIC); }
    /// Return operand references.
    /// @param index Operand index. @return Manager-filtered outgoing edges.
    std::vector<symbol::ReferencePtr> getOperandReferences(int index) const override { return program_->getReferenceManager().getReferencesFrom(address_, index); }
    /// Return primary reference.
    /// @param index Operand index. @return Manager-selected edge or null.
    symbol::ReferencePtr getPrimaryReference(int index) const override { return program_->getReferenceManager().getPrimaryReferenceFrom(address_, index); }
    /// Add mnemonic edge.
    /// @param refAddr Destination. @param refType Type. @param sourceType Provenance.
    void addMnemonicReference(const address::AddressPtr& refAddr, const symbol::RefType& refType, const symbol::SourceType& sourceType) override {
        program_->getReferenceManager().addMemoryReference(address_, refAddr, refType, sourceType, listing::CodeUnit::MNEMONIC);
    }
    /// Add operand edge.
    /// @param index Operand index. @param refAddr Destination. @param type Reference type. @param sourceType Provenance.
    void addOperandReference(int index, const address::AddressPtr& refAddr, const symbol::RefType& type, const symbol::SourceType& sourceType) override {
        program_->getReferenceManager().addMemoryReference(address_, refAddr, type, sourceType, index);
    }
    /// Remove matching mnemonic edge.
    /// @param refAddr Destination.
    void removeMnemonicReference(const address::AddressPtr& refAddr) override { removeOperandReference(CodeUnit::MNEMONIC, refAddr); }
    /// Remove matching operand edge.
    /// @param index Operand index. @param refAddr Destination.
    void removeOperandReference(int index, const address::AddressPtr& refAddr) override {
        if (auto reference = program_->getReferenceManager().getReference(address_, refAddr, index)) program_->getReferenceManager().deleteReference(reference);
    }
    /// Data instance settings are mutable.
    /// @return False.
    bool isImmutableSettings() const override { return false; }
    /// This runtime has no settings-definition registry, so any opaque setting key is accepted.
    /// @param settingsDefinition Source definition identity. @return True for this program-local value map.
    bool isChangeAllowed(const ghidra::docking::settings::SettingsDefinition& settingsDefinition) const override { (void)settingsDefinition; return true; }
    /// Read signed instance setting.
    /// @param name Key. @return Long value or null.
    std::optional<std::int64_t> getLong(std::string_view name) const override {
        const auto found = settings_.find(name);
        if (found == settings_.end()) return std::nullopt;
        if (const auto* value = std::get_if<std::int64_t>(&found->second)) return *value;
        return std::nullopt;
    }
    /// Read string instance setting.
    /// @param name Key. @return Text or null.
    std::optional<std::string> getString(std::string_view name) const override {
        const auto found = settings_.find(name);
        if (found == settings_.end()) return std::nullopt;
        if (const auto* value = std::get_if<std::string>(&found->second)) return *value;
        return std::nullopt;
    }
    /// Read nullable setting variant.
    /// @param name Key. @return Retained source category or monostate.
    ghidra::docking::settings::SettingsValue getValue(std::string_view name) const override {
        const auto found = settings_.find(name);
        return found == settings_.end() ? ghidra::docking::settings::SettingsValue{} : found->second;
    }
    /// Set signed setting.
    /// @param name Key. @param value Java long value.
    void setLong(std::string_view name, std::int64_t value) override { settings_[std::string(name)] = value; }
    /// Set text setting.
    /// @param name Key. @param value Text value.
    void setString(std::string_view name, std::string value) override { settings_[std::string(name)] = std::move(value); }
    /// Set nullable typed setting.
    /// @param name Key. @param value Source variant.
    void setValue(std::string_view name, ghidra::docking::settings::SettingsValue value) override { settings_[std::string(name)] = std::move(value); }
    /// Clear one instance setting.
    /// @param name Key.
    void clearSetting(std::string_view name) override { settings_.erase(std::string(name)); }
    /// Clear all instance settings.
    void clearAllSettings() override { settings_.clear(); }
    /// Return stored names in stable key order.
    /// @return Current instance setting keys.
    std::vector<std::string> getNames() const override {
        std::vector<std::string> result;
        for (const auto& [name, value] : settings_) { (void)value; result.push_back(name); }
        return result;
    }
    /// Test whether no instance settings are stored.
    /// @return True when empty.
    bool isEmpty() const override { return settings_.empty(); }
    /// No separate default settings object is currently modeled.
    /// @return Null.
    ghidra::docking::settings::Settings* getDefaultSettings() const override { return nullptr; }
};

/// Ordered instruction/data Listing backed by the Program's memory and managers.
class InMemoryListing final : public Listing {
    /// Program must outlive this concrete Listing.
    Program* program_;
    /// Instruction starts in address order; offcuts are resolved by range containment.
    std::map<address::AddressPtr, InstructionPtr, address::AddressLess> instructions_;
    /// Explicit data starts; undefined data is a synthetic cached view, not a definition record.
    std::map<address::AddressPtr, DataPtr, address::AddressLess> data_;
    /// Stable synthetic undefined-byte units created on demand.
    mutable std::map<address::AddressPtr, DataPtr, address::AddressLess> undefined_;
    /// Program comments keyed by exact address and source comment category.
    std::map<address::AddressPtr, std::map<CommentType, std::string>, address::AddressLess> comments_;
    /// Program event callback lets code-unit edits participate in transaction-batched scheduler notification.
    std::function<void(const CodeUnitPtr&, bool)> codeUnitChanged_;
    /// Optional event callback keeps Listing independent from Program's listener dispatch module.
    std::function<void(const address::AddressPtr&, CommentType, std::optional<std::string>, std::string)> commentChanged_;

    /// Snapshot a typed shared-pointer vector as its source iterator.
    /// @tparam T Element interface. @param values Ordered values.
    /// @return Independent cursor.
    template<class T, class Iterator>
    static Iterator makeIterator(std::vector<std::shared_ptr<T>> values) {
        auto cursor = std::make_shared<std::size_t>(); auto retained = std::make_shared<std::vector<std::shared_ptr<T>>>(std::move(values));
        return Iterator([cursor, retained] { return *cursor < retained->size(); }, [cursor, retained] {
            if (*cursor >= retained->size()) throw std::out_of_range("NoSuchElementException");
            return (*retained)[(*cursor)++];
        });
    }
    /// Find containing instruction/data by its nearest preceding start.
    /// @tparam T Code-unit interface. @param values Ordered unit map. @param addr Candidate byte.
    /// @return Containing unit or null.
    template<class T>
    static std::shared_ptr<T> containing(const std::map<address::AddressPtr, std::shared_ptr<T>, address::AddressLess>& values,
                                         const address::AddressPtr& addr) {
        if (!addr) return nullptr;
        auto found = values.upper_bound(addr);
        if (found == values.begin()) return nullptr;
        --found;
        return found->second->contains(addr) ? found->second : nullptr;
    }
    /// Select the same intersecting unit snapshot using the ordered nonoverlapping listing index.
    /// @tparam T Stored instruction/data interface. @param values Units indexed by start address.
    /// @param set Source disjoint range restriction. @param forward Snapshot traversal direction.
    /// @return Each intersecting unit once, in original start order; offcut range intersections are included.
    /// Original: native index mapping for Ghidra Listing.getInstructions/getDefinedData(AddressSetView,boolean).
    template<class T>
    static std::vector<std::shared_ptr<T>> intersectingUnits(
        const std::map<address::AddressPtr, std::shared_ptr<T>, address::AddressLess>& values,
        const address::AddressSetView& set, bool forward) {
        std::vector<std::shared_ptr<T>> result;
        auto ranges = set.getAddressRanges(true);
        while (ranges.hasNext()) {
            const auto range = ranges.next();
            const auto start = range->getMinAddress();
            const auto end = range->getMaxAddress();
            auto entry = values.lower_bound(start);
            if (entry != values.begin()) {
                const auto previous = std::prev(entry);
                if (previous->first->hasSameAddressSpace(start) &&
                    previous->second->getMaxAddress()->compareTo(start) >= 0) entry = previous;
            }
            for (; entry != values.end() && entry->first->compareTo(end) <= 0; ++entry) {
                if (!entry->first->hasSameAddressSpace(start)) continue;
                // One unit can intersect multiple separated query ranges; sorted disjoint listing units
                // guarantee it remains the last emitted item, so this preserves set-based deduplication.
                if (result.empty() || result.back() != entry->second) result.push_back(entry->second);
            }
        }
        if (!forward) std::ranges::reverse(result);
        return result;
    }
public:
    /// Bind listing reads and writes to one program.
    /// @param program Program owner.
    explicit InMemoryListing(Program& program,
        std::function<void(const CodeUnitPtr&, bool)> codeUnitChanged = {},
        std::function<void(const address::AddressPtr&, CommentType, std::optional<std::string>, std::string)> commentChanged = {})
        : program_(&program), codeUnitChanged_(std::move(codeUnitChanged)), commentChanged_(std::move(commentChanged)) {}
    /// Insert an instruction returned by Program/Sleigh decode after range validation.
    /// @param instruction Instruction to adopt; its Program must match.
    void addInstruction(const InstructionPtr& instruction) {
        if (!instruction || &instruction->getProgram() != program_) throw std::invalid_argument("Instruction belongs to another Program");
        const auto start = instruction->getMinAddress(); const auto end = instruction->getMaxAddress();
        if (!program_->getMemory().contains(start, end)) throw ghidra::program::model::util::CodeUnitInsertionException("Instruction range is not mapped memory");
        if (!isUndefined(start, end)) throw ghidra::program::model::util::CodeUnitInsertionException("Instruction overlaps an existing code unit");
        instructions_.emplace(start, instruction);
        undefined_.erase(start);
        if (codeUnitChanged_) codeUnitChanged_(instruction, true);
    }
    /// Adopt an explicitly constructed data unit after complete range checks.
    /// @param data Data identity to retain.
    void addData(const DataPtr& data) {
        if (!data || &data->getProgram() != program_) throw std::invalid_argument("Data belongs to another Program");
        const auto start = data->getMinAddress(); const auto end = data->getMaxAddress();
        if (!isUndefined(start, end))
            throw ghidra::program::model::util::CodeUnitInsertionException("Data range is unmapped or overlaps an existing code unit");
        data_.emplace(start, data);
        if (codeUnitChanged_) codeUnitChanged_(data, true);
    }
    /// Return stored instruction count.
    /// @return Number of instruction starts.
    std::int64_t getNumInstructions() const override { return static_cast<std::int64_t>(instructions_.size()); }
    /// Return explicit definition count.
    /// @return Number of data records.
    std::int64_t getNumDefinedData() const override { return static_cast<std::int64_t>(data_.size()); }
    /// Exact instruction start lookup.
    /// @param addr Address. @return Instruction or null.
    InstructionPtr getInstructionAt(const address::AddressPtr& addr) const override {
        const auto found = instructions_.find(addr); return found == instructions_.end() ? nullptr : found->second;
    }
    /// Containing instruction including interior bytes.
    /// @param addr Candidate. @return Instruction or null.
    InstructionPtr getInstructionContaining(const address::AddressPtr& addr) const override { return containing(instructions_, addr); }
    /// Find next start, strictly after supplied value.
    /// @param addr Exclusive start. @return Next instruction or null.
    InstructionPtr getInstructionAfter(const address::AddressPtr& addr) const override {
        const auto found = instructions_.upper_bound(addr); return found == instructions_.end() ? nullptr : found->second;
    }
    /// Find previous start, strictly before supplied value.
    /// @param addr Exclusive start. @return Previous instruction or null.
    InstructionPtr getInstructionBefore(const address::AddressPtr& addr) const override {
        auto found = instructions_.lower_bound(addr); if (found == instructions_.begin()) return nullptr; return std::prev(found)->second;
    }
    /// Find explicit data or undefined byte at exact start.
    /// @param addr Candidate. @return Data unit or null.
    DataPtr getDataAt(const address::AddressPtr& addr) const override {
        if (auto found = data_.find(addr); found != data_.end()) return found->second;
        return getUndefinedDataAt(addr);
    }
    /// Find explicit or synthetic data containing one byte.
    /// @param addr Candidate. @return Data or null.
    DataPtr getDataContaining(const address::AddressPtr& addr) const override {
        if (auto value = containing(data_, addr)) return value;
        return getUndefinedDataAt(addr);
    }
    /// Find only an explicit exact data start.
    /// @param addr Candidate. @return Defined data or null.
    DataPtr getDefinedDataAt(const address::AddressPtr& addr) const override { const auto found = data_.find(addr); return found == data_.end() ? nullptr : found->second; }
    /// Find explicit data including offcuts.
    /// @param addr Candidate. @return Containing explicit data or null.
    DataPtr getDefinedDataContaining(const address::AddressPtr& addr) const override { return containing(data_, addr); }
    /// Resolve one undefined mapped byte unless an instruction/definition owns it.
    /// @param addr Candidate byte. @return Cached synthetic unit or null.
    DataPtr getUndefinedDataAt(const address::AddressPtr& addr) const override {
        if (!addr || getInstructionContaining(addr) || getDefinedDataContaining(addr) || !program_->getMemory().contains(addr)) return nullptr;
        if (const auto found = undefined_.find(addr); found != undefined_.end()) return found->second;
        auto data = std::make_shared<InMemoryData>(*program_, addr, ghidra::program::model::data::Undefined::getUndefinedDataType(1), 1, false);
        undefined_.emplace(addr, data);
        return data;
    }
    /// Return exact starting code unit, synthesizing undefined only when no explicit unit exists.
    /// @param addr Candidate. @return Unit or null.
    CodeUnitPtr getCodeUnitAt(const address::AddressPtr& addr) const override {
        if (auto instruction = getInstructionAt(addr)) return instruction;
        if (auto data = getDefinedDataAt(addr)) return data;
        return getUndefinedDataAt(addr);
    }
    /// Return containing code unit, including instruction/data offcuts.
    /// @param addr Candidate. @return Unit or null.
    CodeUnitPtr getCodeUnitContaining(const address::AddressPtr& addr) const override {
        if (auto instruction = getInstructionContaining(addr)) return instruction;
        if (auto data = getDefinedDataContaining(addr)) return data;
        return getUndefinedDataAt(addr);
    }
    /// Iterate instructions intersecting a set in ascending or descending start order.
    /// @param set Address restriction. @param forward Direction. @return Snapshot instruction cursor.
    InstructionIterator getInstructions(const address::AddressSetView& set, bool forward) const override {
        return makeIterator<Instruction, InstructionIterator>(intersectingUnits(instructions_, set, forward));
    }
    /// Iterate starts inclusively from a requested address.
    /// @param start Inclusive bound. @param forward Direction. @return Snapshot instruction cursor.
    InstructionIterator getInstructions(const address::AddressPtr& start, bool forward) const override {
        std::vector<InstructionPtr> result;
        for (auto it = forward ? instructions_.lower_bound(start) : instructions_.upper_bound(start); forward ? it != instructions_.end() : it != instructions_.begin();) {
            if (forward) { result.push_back(it->second); ++it; } else { --it; result.push_back(it->second); }
        }
        return makeIterator<Instruction, InstructionIterator>(std::move(result));
    }
    /// Iterate explicitly defined data intersecting a set.
    /// @param set Address filter. @param forward Direction. @return Snapshot cursor.
    DataIterator getDefinedData(const address::AddressSetView& set, bool forward) const override {
        return makeIterator<Data, DataIterator>(intersectingUnits(data_, set, forward));
    }
    /// Iterate defined data starts inclusively from a bound.
    /// @param start Inclusive bound. @param forward Direction. @return Snapshot cursor.
    DataIterator getDefinedData(const address::AddressPtr& start, bool forward) const override {
        std::vector<DataPtr> result;
        for (auto it = forward ? data_.lower_bound(start) : data_.upper_bound(start); forward ? it != data_.end() : it != data_.begin();) {
            if (forward) { result.push_back(it->second); ++it; } else { --it; result.push_back(it->second); }
        }
        return makeIterator<Data, DataIterator>(std::move(result));
    }
    /// Delegate function entry iteration.
    /// @param set Entry set. @param forward Direction. @return Function manager cursor.
    FunctionIterator getFunctions(const address::AddressSetView& set, bool forward) const override { return program_->getFunctionManager().getFunctions(set, forward); }
    /// Delegate containing function query.
    /// @param addr Candidate. @return Body owner or null.
    FunctionPtr getFunctionContaining(const address::AddressPtr& addr) const override { return program_->getFunctionManager().getFunctionContaining(addr); }
    /// Delegate exact entry lookup to the Program's function manager.
    /// @param addr Candidate entry address.
    /// @return Function registered at that exact entry or null.
    FunctionPtr getFunctionAt(const address::AddressPtr& addr) const override { return program_->getFunctionManager().getFunctionAt(addr); }
    /// Iterate complete source code units intersecting each selected range.
    /// @param set Inclusive selection, potentially discontiguous.
    /// @param forward Ascending or descending source address order.
    /// @return Snapshot containing each intersecting code unit once, including undefined loaded bytes.
    CodeUnitIterator getCodeUnits(const address::AddressSetView& set, bool forward) const override {
        std::vector<CodeUnitPtr> result;
        std::unordered_set<const CodeUnit*> emitted;
        const auto blocks = program_->getMemory().getBlocks();
        auto ranges = set.getAddressRanges(forward);
        while (ranges.hasNext()) {
            const auto range = ranges.next();
            const auto first = range->getMinAddress();
            const auto last = range->getMaxAddress();
            auto cursor = forward ? first : last;
            while (forward ? cursor->compareTo(last) <= 0 : cursor->compareTo(first) >= 0) {
                if (auto unit = getCodeUnitContaining(cursor)) {
                    if (emitted.insert(unit.get()).second) result.push_back(unit);
                    const auto edge = forward ? unit->getMaxAddress() : unit->getMinAddress();
                    if (forward ? edge->compareTo(last) >= 0 : edge->compareTo(first) <= 0) break;
                    try { cursor = forward ? edge->addNoWrap(1) : edge->subtractNoWrap(1); }
                    catch (const std::exception&) { break; }
                    continue;
                }
                // A selected range can include gaps between loaded PE sections; skip those holes by block boundary.
                address::AddressPtr next;
                for (const auto& block : blocks) {
                    if (!block->getStart()->hasSameAddressSpace(cursor)) continue;
                    if (forward) {
                        const auto candidate = block->getStart();
                        if (candidate->compareTo(cursor) > 0 && candidate->compareTo(last) <= 0 &&
                            (!next || candidate->compareTo(next) < 0)) next = candidate;
                    } else {
                        const auto candidate = block->getEnd();
                        if (candidate->compareTo(cursor) < 0 && candidate->compareTo(first) >= 0 &&
                            (!next || candidate->compareTo(next) > 0)) next = candidate;
                    }
                }
                if (!next) break;
                cursor = next;
            }
        }
        return makeIterator<CodeUnit, CodeUnitIterator>(std::move(result));
    }
    /// Test a mapped region contains no defined code units.
    /// @param start First byte. @param end Last byte. @return True when wholly mapped and unoccupied.
    bool isUndefined(const address::AddressPtr& start, const address::AddressPtr& end) const override {
        if (!start || !end || !start->hasSameAddressSpace(end) || start->compareTo(end) > 0 ||
            !program_->getMemory().contains(start, end)) return false;
        // Stored units never overlap within their ordered maps. The last start at/before end is the
        // only possible overlap: earlier units end before it, and later units start outside the query.
        const auto instructionEnd = instructions_.upper_bound(end);
        if (instructionEnd != instructions_.begin() &&
            std::prev(instructionEnd)->second->getMaxAddress()->compareTo(start) >= 0) return false;
        const auto dataEnd = data_.upper_bound(end);
        if (dataEnd != data_.begin() && std::prev(dataEnd)->second->getMaxAddress()->compareTo(start) >= 0) return false;
        return true;
    }
    /// Create fixed-length data using the type's declared size.
    /// @param addr Start. @param dataType Type. @return Retained defined unit.
    DataPtr createData(const address::AddressPtr& addr, const data::DataTypePtr& dataType) override {
        if (!dataType || dataType->getLength() <= 0) throw std::invalid_argument("Data type requires an explicit positive length");
        return createData(addr, dataType, dataType->getLength());
    }
    /// Create fixed-length data and adopt it after range checks.
    /// @param addr Start. @param dataType Type. @param length Actual byte width.
    /// @return Retained data identity.
    DataPtr createData(const address::AddressPtr& addr, const data::DataTypePtr& dataType, int length) override {
        if (!addr || !dataType || length <= 0 || isUndefined(addr, addr->addNoWrap(length - 1)) == false)
            throw std::invalid_argument("Defined data range is invalid, unmapped or already occupied");
        auto result = std::make_shared<InMemoryData>(*program_, addr, dataType, length, true);
        addData(result);
        return result;
    }
    /// Clear whole units that intersect the requested range and remove their outgoing references.
    /// @param startAddr First byte. @param endAddr Last byte. @param clearContext Whether context should be cleared.
    void clearCodeUnits(const address::AddressPtr& startAddr, const address::AddressPtr& endAddr, bool clearContext) override {
        if (!startAddr || !endAddr || !startAddr->hasSameAddressSpace(endAddr) || startAddr->compareTo(endAddr) > 0)
            throw std::invalid_argument("Code-unit clear range is invalid");
        auto& referenceManager = program_->getReferenceManager();
        address::AddressSet clearRange;
        clearRange.addRange(startAddr, endAddr);
        auto sources = referenceManager.getReferenceSourceIterator(clearRange, true);
        while (sources.hasNext()) referenceManager.removeAllReferencesFrom(sources.next());
        auto destinations = referenceManager.getReferenceDestinationIterator(startAddr, true);
        while (destinations.hasNext()) {
            auto destination = destinations.next();
            if (!destination || destination->compareTo(endAddr) > 0) break;
            auto incoming = referenceManager.getReferencesTo(destination);
            while (incoming.hasNext()) referenceManager.deleteReference(incoming.next());
        }
        for (auto it = instructions_.begin(); it != instructions_.end();) {
            if (it->second->getMinAddress()->compareTo(endAddr) <= 0 && it->second->getMaxAddress()->compareTo(startAddr) >= 0) {
                if (codeUnitChanged_) codeUnitChanged_(it->second, false);
                it = instructions_.erase(it);
            } else ++it;
        }
        for (auto it = data_.begin(); it != data_.end();) {
            if (it->second->getMinAddress()->compareTo(endAddr) <= 0 && it->second->getMaxAddress()->compareTo(startAddr) >= 0) {
                if (codeUnitChanged_) codeUnitChanged_(it->second, false);
                it = data_.erase(it);
            } else ++it;
        }
        for (auto it = undefined_.begin(); it != undefined_.end();) it = it->first->compareTo(startAddr) >= 0 && it->first->compareTo(endAddr) <= 0 ? undefined_.erase(it) : std::next(it);
        (void)clearContext;
    }
    /// Store, replace or clear one address/comment-kind value.
    /// @param address Mapped PE address. @param commentType Source comment category. @param comment Text; empty clears.
    void setComment(const address::AddressPtr& address, CommentType commentType, std::string comment) override {
        if (!address || !program_->getMemory().contains(address)) throw std::invalid_argument("Comment address is not mapped memory");
        auto& byType = comments_[address];
        std::optional<std::string> old;
        if (const auto found = byType.find(commentType); found != byType.end()) old = found->second;
        if (comment.empty()) byType.erase(commentType);
        else byType[commentType] = comment;
        if (byType.empty()) comments_.erase(address);
        if (commentChanged_) commentChanged_(address, commentType, std::move(old), std::move(comment));
    }
    /// Read a retained comment for runtime clients and focused validation.
    /// @param address Program location. @param commentType Source kind.
    /// @return Current comment text or null when absent.
    std::optional<std::string> getComment(const address::AddressPtr& address, CommentType commentType) const {
        const auto found = comments_.find(address);
        if (found == comments_.end()) return std::nullopt;
        const auto value = found->second.find(commentType);
        return value == found->second.end() ? std::nullopt : std::optional(value->second);
    }
};

} // namespace ghidra::program::model::listing
