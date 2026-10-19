// Module purpose: compose the concrete NEW analyzer runtime over one immutable PE image and Sleigh service.
// Program is the lifetime boundary for mapped bytes, address/language models, context, listings, symbols, functions,
// references, options and analysis mutations; decoding always goes through the supplied Sleigh service.
export module analyzers_new.runtime:InMemoryProgram;
import std;
import analyzers_new.model;
import :InMemoryAddressFactory;
import :InMemoryReferenceManager;
import :InMemoryOptions;
import :InMemoryServices;
import :InMemoryFunctions;
import :InMemoryInstruction;
import :InMemoryListing;
import :InMemoryReferenceManager;
import :InMemoryOptions;
import recode.core.address;
import recode.core.bytes;
import recode.core.processor_context;
import recode.service.pe_loader;
import recode.service.sleigh;
import analyzers_new.PseudoDisassemblerContext;
import analyzers_new.ProcessorContextDefaults;
import analyzers_new.compiler_injections;

export namespace ghidra::framework::model {

/// Active outer transaction status shared with Program callers.
class InMemoryTransactionInfo final : public TransactionInfo {
    /// Stable outer transaction ID; nested tokens do not replace it.
    std::int64_t id_{};
    /// Source description attached to the outermost begin call.
    std::string description_;
    /// Nested transaction descriptions in begin order.
    std::vector<std::string> nested_;
    /// Source state after outer completion or nested abort request.
    Status status_{Status::COMMITTED};
    /// Whether the last outer transaction actually committed.
    bool committed_{};
public:
    /// Begin a new outer transaction snapshot.
    /// @param id New monotonically increasing transaction identity. @param description Source description.
    void begin(std::int64_t id, std::string description) {
        id_ = id; description_ = std::move(description); nested_.clear(); status_ = Status::NOT_DONE; committed_ = false;
    }
    /// Record nested work in source order.
    /// @param description Nested transaction label.
    void push(std::string description) { nested_.push_back(std::move(description)); }
    /// Pop the final nested description.
    void pop() { if (nested_.empty()) throw std::logic_error("No nested transaction to close"); nested_.pop_back(); }
    /// End the outer transaction with its source outcome.
    /// @param commit Requested outcome.
    void finish(bool commit) { status_ = commit ? Status::COMMITTED : Status::ABORTED; committed_ = commit; }
    /// Mark nested work as aborting its outer transaction.
    void abort() { status_ = Status::NOT_DONE_BUT_ABORTED; committed_ = false; }
    /// Read outer transaction identity.
    /// @return Monotonic process-local ID.
    std::int64_t getID() const override { return id_; }
    /// Read outer transaction description.
    /// @return Stable text.
    std::string getDescription() const override { return description_; }
    /// Read nested descriptions.
    /// @return Current nested stack in source begin order.
    std::vector<std::string> getOpenSubTransactions() const override { return nested_; }
    /// Read transaction status.
    /// @return Current source state.
    Status getStatus() const override { return status_; }
    /// Read database commit status.
    /// @return True only when the outer transaction committed.
    bool hasCommittedDBTransaction() const override { return committed_; }
};

} // namespace ghidra::framework::model

export namespace ghidra::program::model::util {

/// Named mutable address marks retained by the owning Program.
class InMemoryAddressSetPropertyMap final : public AddressSetPropertyMap {
    /// Current inclusive property set.
    address::AddressSet values_;
public:
    /// Add an inclusive range.
    /// @param start First address. @param end Last address.
    void add(const address::AddressPtr& start, const address::AddressPtr& end) override { values_.addRange(start, end); }
    /// Union an address set into this property.
    /// @param addressSet Source set.
    void add(const address::AddressSetView& addressSet) override { values_.add(addressSet); }
    /// Replace complete property contents.
    /// @param addressSet New set.
    void set(const address::AddressSetView& addressSet) override { values_ = address::AddressSet(addressSet); }
    /// Remove a range.
    /// @param start First address. @param end Last address.
    void remove(const address::AddressPtr& start, const address::AddressPtr& end) override { values_.deleteRange(start, end); }
    /// Remove every address in a set.
    /// @param addressSet Removed values.
    void remove(const address::AddressSetView& addressSet) override { values_.deleteSet(addressSet); }
    /// Return independent state snapshot.
    /// @return Mutable copy.
    address::AddressSet getAddressSet() const override { return address::AddressSet(values_); }
    /// Iterate all marked byte addresses in source ascending order.
    /// @return Source cursor.
    address::AddressIterator getAddresses() const override { return values_.getAddresses(true); }
    /// Iterate marked ranges in source order.
    /// @return Source range cursor.
    address::AddressRangeIterator getAddressRanges() const override { return values_.getAddressRanges(true); }
    /// Clear stored marks.
    void clear() override { values_.clear(); }
    /// Test one mark.
    /// @param addr Candidate address. @return Membership.
    bool contains(const address::AddressPtr& addr) const override { return values_.contains(addr); }
};

} // namespace ghidra::program::model::util

export namespace ghidra::program::model::listing {

/// Concrete Program owning the source-compatible in-memory analyzer model for one PE/Sleigh pair.
class InMemoryProgram final : public Program {
    /// Immutable loaded PE backing every mapped byte and parsed metadata row.
    std::shared_ptr<const recode::services::pe_loader::PeImage> image_;
    /// Decoder whose language ID must match the image architecture.
    std::shared_ptr<recode::services::sleigh::SleighService> sleigh_;
    /// PE pointer width in bytes.
    int pointerSize_{};
    /// Program-managed core model dependencies.
    std::unique_ptr<address::InMemoryAddressFactory> addressFactory_;
    std::unique_ptr<data::InMemoryDataOrganization> dataOrganization_;
    std::unique_ptr<lang::InMemoryCompilerSpec> compiler_;
    std::unique_ptr<lang::InMemoryLanguage> language_;
    std::unique_ptr<InMemoryProgramContext> context_;
    /// Implicit defaults from the processor spec mapped to the actually loaded SLA.
    std::unique_ptr<lang::ProcessorContextDefaults> processorDefaults_;
    std::unique_ptr<data::InMemoryDataTypeManager> dataTypes_;
    std::unique_ptr<InMemoryBookmarkManager> bookmarks_;
    std::unique_ptr<reloc::InMemoryRelocationTable> relocations_;
    std::unique_ptr<ghidra::program::database::mem::MemoryMapDB> memory_;
    std::unique_ptr<symbol::InMemorySymbolTable> symbols_;
    std::unique_ptr<symbol::InMemoryReferenceManager> references_;
    std::unique_ptr<InMemoryFunctionManager> functions_;
    std::unique_ptr<InMemoryListing> listing_;
    /// PE preferred image base and domain display identity.
    address::AddressPtr imageBase_;
    std::string name_{"PE image"};
    /// Stable options groups and address property maps lazily created by source API calls.
    mutable std::map<std::string, std::unique_ptr<ghidra::framework::options::InMemoryOptions>, std::less<>> options_;
    std::map<std::string, ghidra::program::model::util::AddressSetPropertyMapPtr, std::less<>> addressMaps_;
    /// Nested outer transaction state; abort status is visible to analysis managers.
    mutable ghidra::framework::model::InMemoryTransactionInfo transactionInfo_;
    std::vector<int> transactionTokens_;
    std::vector<std::function<void()>> closeListeners_;
    std::vector<std::shared_ptr<ghidra::framework::model::DomainObjectListener>> listeners_;
    /// Pending source changes retained until one default/private listener batch is dispatched.
    std::vector<std::shared_ptr<ghidra::framework::model::DomainObjectChangeRecord>> pendingEvents_;
    /// Function body snapshots detect source BODY_CHANGED events on later flushes.
    std::map<const Function*, std::pair<FunctionPtr, address::AddressSet>> announcedFunctionBodies_;
    /// Last function revision collected into typed source domain events.
    std::uint64_t collectedFunctionVersion_ = 0;
    /// Private queues retain independently buffered copies of every event batch.
    struct PrivateQueue {
        /// Stable caller-visible identity.
        std::shared_ptr<ghidra::framework::model::EventQueueID> id;
        /// Owning recipient.
        std::shared_ptr<ghidra::framework::model::DomainObjectListener> listener;
        /// Source delay policy, retained for API parity; delivery remains explicitly flushed.
        int delayMillis;
        /// Ordered records not yet delivered to this queue's listener.
        std::vector<std::shared_ptr<ghidra::framework::model::DomainObjectChangeRecord>> records;
    };
    std::vector<PrivateQueue> privateQueues_;
    int nextTransactionToken_{1};
    int nextTransactionID_{1};
    bool closed_{};
    bool flushingEvents_{};

    /// Queue a source ProgramChangeRecord for batched listener delivery.
    /// @param event Program event identity. @param start Inclusive range start. @param end Inclusive range end.
    /// @param affected Changed entity identity. @param oldValue Previous source value. @param newValue New source value.
    void record(ghidra::program::util::ProgramEvent event, address::AddressPtr start, address::AddressPtr end,
                std::any affected, std::any oldValue, std::any newValue) {
        pendingEvents_.push_back(std::make_shared<ghidra::program::util::ProgramChangeRecord>(
            event, std::move(start), std::move(end), std::move(affected), std::move(oldValue), std::move(newValue)));
    }

    /// Discover changes made through concrete managers since their last event flush.
    void collectModelEvents() {
        // Listing insertion/removal and instruction flow changes emit ordered records directly.
        // Rescanning all instructions here duplicates those events and makes every queued task O(listing size).
        const auto version = functions_->getMutationVersion();
        if (version == collectedFunctionVersion_) return;
        std::unordered_set<const Function*> currentFunctions;
        auto functions = functions_->getFunctions(true);
        while (functions.hasNext()) {
            auto function = functions.next();
            currentFunctions.insert(function.get());
            address::AddressSet body(function->getBody());
            const auto found = announcedFunctionBodies_.find(function.get());
            if (found == announcedFunctionBodies_.end()) {
                record(ghidra::program::util::ProgramEvent::FUNCTION_ADDED, function->getEntryPoint(),
                       function->getEntryPoint(), function, {}, function);
                record(ghidra::program::util::ProgramEvent::FUNCTION_BODY_CHANGED, body.getMinAddress(),
                       body.getMaxAddress(), function, {}, body);
                announcedFunctionBodies_.emplace(function.get(), std::pair{function, std::move(body)});
            } else if (!found->second.second.equals(body)) {
                auto oldBody = found->second.second;
                record(ghidra::program::util::ProgramEvent::FUNCTION_BODY_CHANGED, body.getMinAddress(),
                       body.getMaxAddress(), function, oldBody, body);
                found->second.second = std::move(body);
            }
        }
        for (auto it = announcedFunctionBodies_.begin(); it != announcedFunctionBodies_.end();) {
            if (currentFunctions.contains(it->first)) { ++it; continue; }
            const auto& [function, body] = it->second;
            record(ghidra::program::util::ProgramEvent::FUNCTION_REMOVED, function->getEntryPoint(),
                   function->getEntryPoint(), function, function, {});
            it = announcedFunctionBodies_.erase(it);
        }
        collectedFunctionVersion_ = version;
    }

    /// Deliver one retained batch to a stable listener snapshot.
    /// @param listener Recipient identity.
    /// @param records Ordered immutable change-record handles.
    void deliver(const std::shared_ptr<ghidra::framework::model::DomainObjectListener>& listener,
                 const std::vector<std::shared_ptr<ghidra::framework::model::DomainObjectChangeRecord>>& records) {
        if (!records.empty()) listener->domainObjectChanged(
            ghidra::framework::model::DomainObjectChangedEvent(this, records));
    }

    /// Validate target image width/machine and map each parsed region as an ordinary MemoryBlockDB.
    void mapPeMemory() {
        auto* ram = addressFactory_->getAddressSpace("ram");
        if (!ram) throw std::logic_error("PE address factory has no ram space");
        const auto regions = image_->regions();
        for (const auto& region : regions) {
            if (region.range.start.space.name() != "ram" || region.range.end.space.name() != "ram")
                throw std::logic_error("PE loader returned a region outside ram");
            const auto length = region.range.end.offset - region.range.start.offset + 1;
            if (length == 0 || length > std::uint64_t(std::numeric_limits<std::int64_t>::max()) ||
                length > std::vector<std::int8_t>().max_size())
                throw std::out_of_range("PE region length cannot be represented by the in-memory block model");
            auto start = ram->getAddress(std::bit_cast<std::int64_t>(region.range.start.offset));
            std::vector<std::int8_t> bytes;
            if (region.initialized) {
                auto read = image_->read({recode::core::AddressSpaceId{"ram"}, region.range.start.offset},
                                         static_cast<std::size_t>(length));
                if (!read) throw std::runtime_error("PE memory region read failed: " + read.error().message);
                bytes.reserve(read->size());
                for (const auto value : read->values()) bytes.push_back(std::bit_cast<std::int8_t>(value));
            }
            std::uint8_t flags = 0;
            if (region.permissions.readable) flags |= 1;
            if (region.permissions.writable) flags |= 2;
            if (region.permissions.executable) flags |= 4;
            memory_->addBlock(std::make_shared<ghidra::program::database::mem::MemoryBlockDB>(
                region.name, start, static_cast<std::int64_t>(length), flags, region.initialized, std::move(bytes)));
        }
        if (regions.empty()) throw std::invalid_argument("PE image contains no mapped memory regions");
    }

    /// Mark parsed AMD64 runtime starts as source loader placeholders without decoding or synthesizing bodies.
    /// Skips zero/chained rows and preserves existing functions or overlapping owners, like markAsFunction.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageRuntimeFunctionEntries_X86.java (markup)
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/util/opinion/AbstractProgramLoader.java (markAsFunction)
    void seedPeRuntimeFunctions() {
        if (image_->parsed_image().coff_header().machine != pe::Machine::amd64) return;
        for (const auto& entry : image_->parsed_image().exception_functions()) {
            if (entry.begin_rva == 0 || entry.chained_function) continue;
            const auto start = imageBase_->addNoWrap(entry.begin_rva);
            if (functions_->getFunctionAt(start) || functions_->getFunctionContaining(start)) continue;
            if (listing_->getDefinedDataAt(start)) continue;
            functions_->createFunction(std::nullopt, start, address::AddressSet(start), symbol::SourceType::IMPORTED);
        }
    }

    /// Seed PE exports/import slots as analyzer-visible symbol identities after all managers exist.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/util/opinion/PeLoader.java (processExports)
    void seedPeSymbols() {
        for (const auto& exported : image_->parsed_image().exported_symbols()) {
            if (exported.forwarded || exported.address_va == 0) continue;
            auto addressValue = addressFactory_->getDefaultAddressSpace().getAddress(
                std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(exported.address_va)));
            symbols_->addExternalEntryPoint(addressValue);
            if (exported.name && !exported.name->empty())
                symbols_->createLabel(addressValue, *exported.name, symbol::SourceType::IMPORTED);
            symbols_->createLabel(addressValue, "Ordinal_" + std::to_string(exported.ordinal), symbol::SourceType::IMPORTED);
        }
        const auto pointerType = dataTypes_->resolve(
            data::PointerDataType::getPointer(nullptr, pointerSize_), nullptr);
        std::uint64_t externalOrdinal = 1;
        for (const auto& descriptor : image_->parsed_image().imports()) {
            for (const auto& imported : descriptor.symbols) {
                auto slot = addressFactory_->getDefaultAddressSpace().getAddress(
                    std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(imported.iat_slot_va)));
                const auto target = imported.name.empty() ? "ordinal_" + std::to_string(imported.ordinal.value_or(0)) : imported.name;
                auto externalAddress = addressFactory_->getAddressSpace("EXTERNAL")->getAddress(
                    std::bit_cast<std::int64_t>(externalOrdinal++));
                auto externalNamespace = symbols_->createExternalNamespace(descriptor.dll_name);
                symbols_->createLabel(externalAddress, target, externalNamespace, symbol::SourceType::ANALYSIS);
                auto pointerData = listing_->createData(slot, pointerType, pointerSize_);
                auto concreteData = std::dynamic_pointer_cast<InMemoryData>(pointerData);
                if (!concreteData) throw std::logic_error("Listing returned a foreign pointer data unit");
                concreteData->setImportedValueTarget(externalAddress);
                symbols_->createLabel(slot, "__imp_" + descriptor.dll_name + "_" + target,
                                      symbol::SourceType::ANALYSIS);
                references_->addMemoryReference(slot, externalAddress, symbol::RefType::DATA,
                                                symbol::SourceType::ANALYSIS, 0);
            }
        }
        if (auto entry = image_->entry_point(); entry) {
            auto addressValue = addressFactory_->getDefaultAddressSpace().getAddress(
                std::bit_cast<std::int64_t>(entry->offset));
            symbols_->createLabel(addressValue, "entry", symbol::SourceType::ANALYSIS);
            symbols_->addExternalEntryPoint(addressValue);
        }
    }

public:
    /// Construct a complete in-memory x86 PE Program over the caller's loaded image and Sleigh service.
    /// @param image Immutable PE image from `PeLoaderService::open`; must outlive all objects borrowed by Program.
    /// @param sleigh Configured x86 Sleigh decoder; decoding errors are propagated as exceptions to the command boundary.
    InMemoryProgram(std::shared_ptr<const recode::services::pe_loader::PeImage> image,
                    std::shared_ptr<recode::services::sleigh::SleighService> sleigh)
        : image_(std::move(image)), sleigh_(std::move(sleigh)) {
        if (!image_ || !sleigh_) throw std::invalid_argument("InMemoryProgram requires non-null PE image and Sleigh service");
        const auto& parsed = image_->parsed_image();
        const auto magic = parsed.optional_header().magic;
        pointerSize_ = magic == 0x20b ? 8 : magic == 0x10b ? 4 : 0;
        const auto machine = parsed.coff_header().machine;
        const bool isAMD64 = machine == pe::Machine::amd64;
        const bool isI386 = machine == pe::Machine::i386;
        if ((!isAMD64 && !isI386) || pointerSize_ == 0 || isAMD64 != (pointerSize_ == 8))
            throw std::invalid_argument("InMemoryProgram currently supports matching x86/AMD64 PE32/PE32+ images only");
        addressFactory_ = std::make_unique<address::InMemoryAddressFactory>(pointerSize_);
        dataOrganization_ = std::make_unique<data::InMemoryDataOrganization>(pointerSize_);
        auto compilerInjections = lang::CompilerPcodeInjectLibrary::loadFromEnvironment(
            pointerSize_ == 8 ? "x86:LE:64:default" : "x86:LE:32:default", "windows");
        compiler_ = std::make_unique<lang::InMemoryCompilerSpec>(*dataOrganization_, [this] {
            return language_ ? language_->getRegister(pointerSize_ == 8 ? "RSP" : "ESP") : nullptr;
        }, std::move(compilerInjections));
        language_ = std::make_unique<lang::InMemoryLanguage>(*addressFactory_, sleigh_, pointerSize_, *compiler_);
        processorDefaults_ = std::make_unique<lang::ProcessorContextDefaults>(sleigh_->specification_path(),
            pointerSize_ == 8 ? "x86:LE:64:default" : "x86:LE:32:default");
        context_ = std::make_unique<InMemoryProgramContext>(*language_);
        dataTypes_ = std::make_unique<data::InMemoryDataTypeManager>(*dataOrganization_);
        bookmarks_ = std::make_unique<InMemoryBookmarkManager>();
        relocations_ = std::make_unique<reloc::InMemoryRelocationTable>(image_, *addressFactory_);
        memory_ = std::make_unique<ghidra::program::database::mem::MemoryMapDB>(*this, false,
            [this](const ghidra::program::model::mem::MemoryBlockPtr& block) {
                if (!block) return;
                record(ghidra::program::util::ProgramEvent::MEMORY_BLOCK_ADDED,
                       block->getStart(), block->getEnd(), block, {}, block);
            });
        mapPeMemory();
        references_ = std::make_unique<symbol::InMemoryReferenceManager>(*this,
            [this](const symbol::ReferencePtr& reference, const ghidra::program::util::ProgramEvent& event) {
                record(event, reference->getFromAddress(), reference->getToAddress(),
                       reference, {}, reference);
            });
        symbols_ = std::make_unique<symbol::InMemorySymbolTable>(*this);
        functions_ = std::make_unique<InMemoryFunctionManager>(*this, *symbols_);
        listing_ = std::make_unique<InMemoryListing>(*this,
            [this](const CodeUnitPtr& unit, bool added) {
                const auto event = added ? ghidra::program::util::ProgramEvent::CODE_ADDED
                                         : ghidra::program::util::ProgramEvent::CODE_REMOVED;
                if (auto instruction = std::dynamic_pointer_cast<Instruction>(unit)) {
                    record(event, instruction->getMinAddress(), instruction->getMaxAddress(), instruction,
                           added ? std::any{} : std::any{instruction}, added ? std::any{instruction} : std::any{});
                } else if (auto data = std::dynamic_pointer_cast<Data>(unit)) {
                    record(event, data->getMinAddress(), data->getMaxAddress(), data,
                           added ? std::any{} : std::any{data}, added ? std::any{data} : std::any{});
                } else {
                    throw std::logic_error("Listing emitted an unknown code-unit type");
                }
            },
            [this](const address::AddressPtr& address, CommentType type,
                   std::optional<std::string> oldValue, std::string newValue) {
                record(ghidra::program::util::ProgramEvent::COMMENT_CHANGED, address, address, type,
                       std::move(oldValue), std::move(newValue));
            });
        const auto imageBase = parsed.optional_header().image_base;
        imageBase_ = addressFactory_->getDefaultAddressSpace().getAddress(std::bit_cast<std::int64_t>(imageBase));
        seedPeRuntimeFunctions();
        seedPeSymbols();
    }

    /// Notify close listeners and deliver the original CLOSED lifecycle record without throwing from destruction.
    ~InMemoryProgram() override {
        closed_ = true;
        try {
            const std::vector<std::shared_ptr<ghidra::framework::model::DomainObjectChangeRecord>> records{
                std::make_shared<ghidra::framework::model::DomainObjectChangeRecord>(
                    ghidra::framework::model::DomainObjectEvent::CLOSED)};
            for (const auto& listener : listeners_) deliver(listener, records);
        } catch (...) {}
        for (const auto& listener : closeListeners_) try { listener(); } catch (...) {}
    }

    /// Return Program-owned concrete Listing.
    /// @return Stable Listing reference.
    Listing& getListing() const override { return *listing_; }
    /// Return function manager.
    /// @return Stable manager reference.
    FunctionManager& getFunctionManager() const override { return *functions_; }
    /// Return symbol table.
    /// @return Stable manager reference.
    symbol::SymbolTable& getSymbolTable() const override { return *symbols_; }
    /// Return reference graph.
    /// @return Stable manager reference.
    symbol::ReferenceManager& getReferenceManager() const override { return *references_; }
    /// Return PE memory.
    /// @return Stable MemoryMapDB view.
    mem::Memory& getMemory() const override { return *memory_; }
    /// Return data-type manager.
    /// @return Stable type registry.
    data::DataTypeManager& getDataTypeManager() const override { return *dataTypes_; }
    /// Return bookmark manager.
    /// @return Stable bookmark registry.
    BookmarkManager& getBookmarkManager() const override { return *bookmarks_; }
    /// Return parsed relocation entries.
    /// @return Stable relocation table.
    reloc::RelocationTable& getRelocationTable() const override { return *relocations_; }
    /// Return language.
    /// @return Sleigh-backed x86 language.
    lang::Language& getLanguage() const override { return *language_; }
    /// Return language identity.
    /// @return PE32 or PE32+ x86 ID.
    lang::LanguageID getLanguageID() const override { return language_->getLanguageID(); }
    /// Return compiler profile.
    /// @return Windows ABI specification.
    lang::CompilerSpec& getCompilerSpec() const override { return *compiler_; }
    /// Return address factory.
    /// @return Program-owned address-space inventory.
    address::AddressFactory& getAddressFactory() const override { return *addressFactory_; }
    /// Return processor context.
    /// @return Program-owned range state.
    ProgramContext& getProgramContext() const override { return *context_; }
    /// Return PE target pointer width.
    /// @return Four or eight bytes.
    int getDefaultPointerSize() const override { return pointerSize_; }
    /// Return lowest mapped address.
    /// @return First memory block start or null.
    address::AddressPtr getMinAddress() const override {
        address::AddressPtr result;
        for (const auto& block : memory_->getBlocks()) if (!result || block->getStart()->compareTo(result) < 0) result = block->getStart();
        return result;
    }
    /// Return highest mapped address.
    /// @return Last memory block end or null.
    address::AddressPtr getMaxAddress() const override {
        address::AddressPtr result;
        for (const auto& block : memory_->getBlocks()) if (!result || block->getEnd()->compareTo(result) > 0) result = block->getEnd();
        return result;
    }
    /// Return preferred PE image base.
    /// @return Stable source RAM address.
    address::AddressPtr getImageBase() const override { return imageBase_; }
    /// Return Program label.
    /// @return Fixed source display name.
    std::string getName() const override { return name_; }
    /// Return loader format.
    /// @return PE format label.
    std::string getExecutableFormat() const override { return "Portable Executable (PE)"; }
    /// Return selected compiler text.
    /// @return Windows compiler description.
    std::string getCompiler() const override { return compiler_->getCompilerSpecDescription().getCompilerSpecName(); }
    /// Return global scope.
    /// @return Stable zero-ID namespace.
    symbol::NamespacePtr getGlobalNamespace() const override { return symbols_->getGlobalNamespace(); }
    /// Resolve a register by canonical name.
    /// @param name Sleigh register name. @return Cached identity or null.
    lang::RegisterPtr getRegister(std::string_view name) const override { return language_->getRegister(name); }
    /// Resolve the largest register beginning at a storage address.
    /// @param address Register-space location. @return Largest known exact-size descriptor.
    lang::RegisterPtr getRegister(address::AddressPtr const& address) const override {
        for (int size = pointerSize_; size > 0; --size) if (auto result = language_->getRegister(address, size)) return result;
        return nullptr;
    }
    /// Resolve an exact-size register.
    /// @param address Register-space location. @param size Exact byte width.
    /// @return Stable register or null.
    lang::RegisterPtr getRegister(address::AddressPtr const& address, std::int32_t size) const override {
        return language_->getRegister(address, size);
    }
    /// Resolve a raw p-code varnode as a processor register.
    /// @param varnode Raw storage node. @return Exact address/size register or null.
    lang::RegisterPtr getRegister(pcode::VarnodePtr const& varnode) const override {
        return varnode && varnode->getAddress()->isRegisterAddress()
            ? language_->getRegister(varnode->getAddress(), varnode->getSize()) : nullptr;
    }
    /// Resolve/create one named address mark map.
    /// @param name Exact property key. @return Existing identity or null.
    ghidra::program::model::util::AddressSetPropertyMapPtr getAddressSetPropertyMap(std::string_view name) const override {
        const auto found = addressMaps_.find(name); return found == addressMaps_.end() ? nullptr : found->second;
    }
    /// Create one named address mark map.
    /// @param name Unique nonempty property key. @return Stable map.
    ghidra::program::model::util::AddressSetPropertyMapPtr createAddressSetPropertyMap(std::string name) override {
        if (name.empty()) throw std::invalid_argument("Address property map name must not be empty");
        if (addressMaps_.contains(name)) throw std::invalid_argument("Address property map already exists: " + name);
        auto value = std::make_shared<ghidra::program::model::util::InMemoryAddressSetPropertyMap>();
        addressMaps_.emplace(std::move(name), value);
        return value;
    }
    /// Return/create one stable hierarchical options group.
    /// @param propertyListName Source group key. @return Shared child/root view.
    ghidra::framework::options::Options& getOptions(std::string_view propertyListName) const override {
        const std::string key(propertyListName);
        auto found = options_.find(key);
        if (found == options_.end()) found = options_.emplace(key,
            std::make_unique<ghidra::framework::options::InMemoryOptions>(key)).first;
        return *found->second;
    }
    /// Read the current transaction; no synthetic ID is returned outside an active transaction.
    /// @return Stable source transaction object.
    ghidra::framework::model::TransactionInfo& getCurrentTransactionInfo() const override {
        if (transactionTokens_.empty()) throw std::logic_error("Program has no active transaction");
        return transactionInfo_;
    }
    /// Begin a nested source transaction.
    /// @param description Source description. @return LIFO token.
    int startTransaction(std::string description) override {
        const int token = nextTransactionToken_++;
        if (transactionTokens_.empty()) transactionInfo_.begin(nextTransactionID_++, std::move(description));
        else transactionInfo_.push(std::move(description));
        transactionTokens_.push_back(token);
        return token;
    }
    /// Complete a nested transaction; abort state propagates to the outer transaction.
    /// @param transactionID LIFO token. @param commit Requested outcome.
    void endTransaction(int transactionID, bool commit) override {
        if (transactionTokens_.empty() || transactionTokens_.back() != transactionID)
            throw std::invalid_argument("Transactions must be ended in last-in-first-out order");
        transactionTokens_.pop_back();
        if (!commit) transactionInfo_.abort();
        if (!transactionTokens_.empty()) { transactionInfo_.pop(); return; }
        const bool publish = commit && transactionInfo_.getStatus() != ghidra::framework::model::Status::NOT_DONE_BUT_ABORTED;
        transactionInfo_.finish(publish);
        if (publish) flushEvents();
    }
    /// Detect newly defined code/functions and synchronously deliver one original-style event batch.
    void flushEvents() override {
        // Explicit source event flushing is also required inside an analysis transaction;
        // analyzer callbacks schedule dependent work before that transaction commits.
        if (flushingEvents_) throw std::logic_error("Recursive Program event flushing is not supported");
        flushingEvents_ = true;
        try {
            collectModelEvents();
            auto batch = std::move(pendingEvents_);
            pendingEvents_.clear();
            for (auto& queue : privateQueues_)
                queue.records.insert(queue.records.end(), batch.begin(), batch.end());
            const auto listeners = listeners_;
            for (const auto& listener : listeners) deliver(listener, batch);
            flushingEvents_ = false;
        } catch (...) {
            flushingEvents_ = false;
            throw;
        }
    }
    /// Create a stable private queue whose events are delivered only when explicitly flushed.
    /// @param listener Recipient. @param delayMillis Source coalescing delay, nonnegative.
    /// @return Opaque shared queue identity.
    std::shared_ptr<ghidra::framework::model::EventQueueID> createPrivateEventQueue(
        const std::shared_ptr<ghidra::framework::model::DomainObjectListener>& listener, int delayMillis) override {
        if (!listener || delayMillis < 0) throw std::invalid_argument("Private event queue requires a listener and nonnegative delay");
        auto id = std::make_shared<ghidra::framework::model::EventQueueID>();
        privateQueues_.push_back({id, listener, delayMillis, {}});
        return id;
    }
    /// Deliver one private queue's buffered record snapshot.
    /// @param eventQueueID Queue identity.
    void flushPrivateEventQueue(const std::shared_ptr<ghidra::framework::model::EventQueueID>& eventQueueID) override {
        const auto found = std::ranges::find_if(privateQueues_, [&](const PrivateQueue& queue) { return queue.id == eventQueueID; });
        if (found == privateQueues_.end()) throw std::invalid_argument("Unknown private event queue identity");
        auto records = std::move(found->records);
        found->records.clear();
        deliver(found->listener, records);
    }
    /// Remove one private queue and release any buffered record handles.
    /// @param eventQueueID Queue identity. @return True when it was retained.
    bool removePrivateEventQueue(const std::shared_ptr<ghidra::framework::model::EventQueueID>& eventQueueID) override {
        const auto found = std::ranges::find_if(privateQueues_, [&](const PrivateQueue& queue) { return queue.id == eventQueueID; });
        if (found == privateQueues_.end()) return false;
        privateQueues_.erase(found);
        return true;
    }
    /// Detect a nested/outer abort.
    /// @return True only while the active transaction has been aborted.
    bool hasTerminatedTransaction() const override {
        return !transactionTokens_.empty() && transactionInfo_.getStatus() == ghidra::framework::model::Status::NOT_DONE_BUT_ABORTED;
    }
    /// Retain an event listener identity.
    /// @param listener Non-null source listener.
    void addListener(const std::shared_ptr<ghidra::framework::model::DomainObjectListener>& listener) override {
        if (!listener) throw std::invalid_argument("Listener must not be null");
        if (std::ranges::find(listeners_, listener) == listeners_.end()) listeners_.push_back(listener);
    }
    /// Remove listener identity.
    /// @param listener Previously added recipient.
    void removeListener(const std::shared_ptr<ghidra::framework::model::DomainObjectListener>& listener) override {
        std::erase(listeners_, listener);
    }
    /// Retain lifecycle callbacks until destruction.
    /// @param listener Nonempty callback.
    void addCloseListener(std::function<void()> listener) override {
        if (!listener) throw std::invalid_argument("Close listener must not be empty");
        if (closed_) { listener(); return; }
        closeListeners_.push_back(std::move(listener));
    }
    /// Report closed state.
    /// @return False for the lifetime of a normally held Program.
    bool isClosed() const override { return closed_; }

    /// Decode a bounded x86 instruction at an initialized executable PE address without inserting it into Listing.
    /// @param address Instruction start in PE RAM.
    /// @return Concrete source Instruction with converted p-code; decoder errors become diagnostics.
    InstructionPtr decodeInstruction(const address::AddressPtr& address) const {
        ghidra::app::util::PseudoDisassemblerContext context(*context_);
        context.flowStart(address);
        return decodeInstruction(address, context);
    }
    /// Decode one instruction with caller-only context overrides.
    /// @param address Instruction start in PE RAM.
    /// @param context Temporary processor context; it never changes Program's persistent context.
    /// @return Concrete source Instruction with converted p-code; decoder errors become diagnostics.
    InstructionPtr decodeInstruction(const address::AddressPtr& address,
                                      const ghidra::app::util::PseudoDisassemblerContext& context) const {
        // Execute-permission policy belongs to the source disassembly caller, not this low-level decoder.
        if (!address || !address->isMemoryAddress() || !memory_->getBlock(address) ||
            !memory_->getBlock(address)->isInitialized()) throw std::invalid_argument("Instruction address is not initialized PE memory");
        std::vector<std::int8_t> buffer;
        int count = 0;
        // A short instruction may end at the last mapped byte, so reduce the fetch window until a complete
        // contiguous initialized span is available instead of rejecting it because all 15 bytes do not fit.
        for (int width = 15; width > 0; --width) {
            buffer.resize(static_cast<std::size_t>(width));
            try { count = memory_->getBytes(address, buffer); break; }
            catch (const ghidra::program::model::mem::MemoryAccessException&) {
                if (width == 1) throw;
            }
        }
        if (count <= 0) throw ghidra::program::model::mem::MemoryAccessException("No initialized byte is available at instruction address");
        std::vector<recode::core::Byte> bytes;
        bytes.reserve(static_cast<std::size_t>(count));
        for (int index = 0; index < count; ++index) bytes.push_back(std::uint8_t(buffer[std::size_t(index)]));
        recode::core::contracts::DecodeRequest request{
            {recode::core::AddressSpaceId{"ram"}, std::bit_cast<std::uint64_t>(address->getOffset())},
            recode::core::Bytes{std::move(bytes)}, processorDefaults_->apply(
                address->getAddressSpace().getName(), address->getUnsignedOffset(), context.build(*language_, address))};
        auto decoded = sleigh_->decode(request);
        if (!decoded) {
            const auto& error = decoded.error();
            if (error.code == recode::core::DiagnosticCode::parse_failure)
                throw ghidra::program::model::lang::UnknownInstructionException(error.message);
            throw std::runtime_error("Sleigh decode failed: " + error.message);
        }
        return std::make_shared<InMemoryInstruction>(*const_cast<InMemoryProgram*>(this), address, std::move(*decoded),
            [owner = const_cast<InMemoryProgram*>(this)](Instruction& instruction,
                const FlowOverride& previous, const FlowOverride& current) {
                const auto retained = owner->listing_->getInstructionAt(instruction.getAddress());
                if (!retained || retained.get() != &instruction) return;
                owner->record(ghidra::program::util::ProgramEvent::FLOW_OVERRIDE_CHANGED,
                    instruction.getAddress(), instruction.getAddress(), retained, previous, current);
            });
    }
};

} // namespace ghidra::program::model::listing
