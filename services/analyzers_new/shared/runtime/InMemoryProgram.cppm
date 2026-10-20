// Module purpose: compose the concrete NEW analyzer runtime over one immutable PE image and Sleigh service.
// Program is the lifetime boundary for mapped bytes, address/language models, context, listings, symbols, functions,
// references, options and analysis mutations; decoding always goes through the supplied Sleigh service.
export module analyzers_new.runtime:InMemoryProgram;
import std;
import analyzers_new.model;
import analyzers_new.StringDataTypes;
import :InMemoryAddressFactory;
import :InMemoryReferenceManager;
import :InMemoryOptions;
import :InMemoryServices;
import :InMemoryFunctions;
import :InMemoryInstruction;
import :InMemoryListing;
import :InMemoryPeStructureDataType;
import :InMemoryReferenceManager;
import :InMemoryOptions;
import recode.core.address;
import recode.core.bytes;
import recode.core.processor_context;
import recode.observability.telemetry;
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

namespace telemetry = recode::observability::telemetry;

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
            data::PointerDataType::getPointer(nullptr, *dataTypes_), nullptr);
        std::uint64_t externalOrdinal = 1;
        for (const auto& descriptor : image_->parsed_image().imports()) {
            for (const auto& imported : descriptor.symbols) {
                auto slot = addressFactory_->getDefaultAddressSpace().getAddress(
                    std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(imported.iat_slot_va)));
                const auto target = imported.name.empty() ? "ordinal_" + std::to_string(imported.ordinal.value_or(0)) : imported.name;
                auto externalAddress = addressFactory_->getAddressSpace("EXTERNAL")->getAddress(
                    std::bit_cast<std::int64_t>(externalOrdinal++));
                auto libraryName = descriptor.dll_name;
                // PE import namespaces use an uppercase canonical library name while mapped string bytes retain case.
                for (auto& character : libraryName)
                    if (character >= 'a' && character <= 'z') character = static_cast<char>(character - 'a' + 'A');
                auto externalNamespace = symbols_->createExternalNamespace(libraryName);
                symbols_->createLabel(externalAddress, target, externalNamespace, symbol::SourceType::IMPORTED);
                // Import markup owns IAT datatype creation; symbol setup only binds its external value when present.
                if (const auto pointerData = listing_->getDefinedDataAt(slot)) {
                    auto concreteData = std::dynamic_pointer_cast<InMemoryData>(pointerData);
                    if (!concreteData) throw std::logic_error("Import slot is occupied by a non-data code unit");
                    const auto actualType = pointerData->getDataType()->getPathName();
                    if (actualType != pointerType->getPathName())
                        throw std::logic_error("Import slot datatype mismatch: expected /pointer, got " + actualType);
                    concreteData->setImportedValueTarget(externalAddress);
                }
                references_->addMemoryReference(slot, externalAddress, symbol::RefType::DATA,
                                                symbol::SourceType::IMPORTED, 0);
            }
        }
        if (auto entry = image_->entry_point(); entry) {
            auto addressValue = addressFactory_->getDefaultAddressSpace().getAddress(
                std::bit_cast<std::int64_t>(entry->offset));
            symbols_->createLabel(addressValue, "entry", symbol::SourceType::IMPORTED);
            symbols_->addExternalEntryPoint(addressValue);
        }
    }

    /// Create one source loader code unit at a file-offset-aligned header or its mapped RVA equivalent.
    /// @param fileOffset Offset from the PE image base after header/section mapping.
    /// @param type Canonical resolved datatype retained by DataTypeManager.
    /// @param length Positive concrete data-unit width, including a terminator for C strings.
    /// @return True when Listing accepted the complete unit; false for invalid ranges or occupied bytes.
    bool createPeLoaderDataUnit(std::uint64_t fileOffset, const data::DataTypePtr& type, int length) {
        if (!type || length <= 0 || fileOffset > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return false;
        const auto address = imageBase_->addNoWrap(static_cast<std::int64_t>(fileOffset));
        if (!address) return false;
        if (const auto existing = listing_->getDefinedDataAt(address)) {
            // Ghidra revisits shared INT/IAT cells; a matching defined unit is a no-op, while synthetic undefined
            // bytes remain replaceable by explicit loader markup.
            return existing->getLength() == length && existing->getDataType()->getPathName() == type->getPathName();
        }
        try {
            listing_->createData(address, type, length);
            return true;
        } catch (const std::exception&) {
            // Ghidra's CHECK_FOR_SPACE mode records the markup failure and continues with other records.
            return false;
        }
    }

    /// Resolve and create one fixed-width loader structure with its canonical path.
    /// @param fileOffset Offset from the mapped PE image base.
    /// @param pathName Absolute Ghidra datatype path.
    /// @param length Positive structure width in bytes.
    /// @return True when the type resolves and Listing accepts the complete unit.
    bool createPeStructureDataUnit(std::uint64_t fileOffset, std::string pathName, std::uint64_t length) {
        if (length == 0 || length > static_cast<std::uint64_t>(std::numeric_limits<int>::max())) return false;
        try {
            const auto type = dataTypes_->resolve(
                std::make_shared<data::InMemoryPeStructureDataType>(std::move(pathName), static_cast<int>(length)),
                nullptr);
            return createPeLoaderDataUnit(fileOffset, type, static_cast<int>(length));
        } catch (const std::exception&) {
            return false;
        }
    }

    /// Add a terminated ASCII data unit only when its terminator occurs before the containing memory-block end.
    /// @param rva Image-relative address of the source C string.
    /// @return True when a bounded terminator is present and Listing accepts the string unit.
    bool createPeTerminatedCString(std::uint64_t rva) {
        const auto imageBase = image_->parsed_image().optional_header().image_base;
        if (rva > std::numeric_limits<std::uint64_t>::max() - imageBase ||
            rva > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) return false;
        const auto address = imageBase_->addNoWrap(static_cast<std::int64_t>(rva));
        if (!address) return false;
        const auto window = image_->parsed_image().read_memory_window(
            imageBase + rva,
            static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max()));
        if (!window) return false;
        const auto terminator = std::find(window->begin(), window->end(), pe::Byte{0});
        if (terminator == window->end()) return false;
        const auto length = static_cast<int>(std::distance(window->begin(), terminator) + 1);
        const auto type = dataTypes_->resolve(data::TerminatedStringDataType::dataType, nullptr);
        return createPeLoaderDataUnit(rva, type, length);
    }

    /// Create one PE length-prefixed UTF-16 resource string with its exact mapped byte extent.
    /// @param rva Image-relative address of the leading WORD character count.
    /// @return True when the complete counted string is readable and Listing accepts the data unit.
    bool createPePascalUnicodeDataUnit(std::uint64_t rva) {
        const auto imageBase = image_->parsed_image().optional_header().image_base;
        if (rva > std::numeric_limits<std::uint64_t>::max() - imageBase) return false;
        const auto prefix = image_->parsed_image().read_memory(imageBase + rva, 2);
        if (!prefix) return false;
        const auto characters = std::uint16_t(std::uint8_t((*prefix)[0])) |
                                (std::uint16_t(std::uint8_t((*prefix)[1])) << 8);
        const auto length = 2U + static_cast<std::uint32_t>(characters) * 2U;
        if (!image_->parsed_image().read_memory(imageBase + rva, length)) return false;
        const auto type = dataTypes_->resolve(
            std::make_shared<data::InMemoryPeStructureDataType>("/PascalUnicode", static_cast<int>(length)), nullptr);
        return createPeLoaderDataUnit(rva, type, static_cast<int>(length));
    }

    /// Mirrors PeLoader.layoutHeaders by defining DOS, Rich, NT, and section-header data units.
    /// @post Adds only fixed aggregate units whose complete mapped ranges are free, preserving source CHECK_FOR_SPACE behavior.
    void seedPeHeaderData() {
        telemetry::Span span{"analyzers_new.program.seed_pe_header_data", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        std::size_t createdCount = 0;
        std::size_t failedCount = 0;
        const auto createData = [&](std::uint64_t offset, std::string path, std::uint64_t length) {
            if (createPeStructureDataUnit(offset, std::move(path), length)) ++createdCount;
            else ++failedCount;
        };
        const auto& parsed = image_->parsed_image();
        const auto& dos = parsed.dos_header();
        constexpr std::uint64_t dosHeaderSize = 64;
        std::uint64_t dosDataEnd = dosHeaderSize;
        if (dos.e_lfanew < 0x10000U) {
            dosDataEnd = dos.e_lfanew;
            if (const auto& rich = parsed.rich_header(); rich && rich->size != 0) dosDataEnd = rich->offset;
        }
        createData(0, "/DOS/IMAGE_DOS_HEADER", std::max(dosHeaderSize, dosDataEnd));

        if (const auto& rich = parsed.rich_header(); rich && rich->size != 0) {
            // PERichTableDataType is 16 marker/padding bytes, 8 per record, and 8 trailing signature/mask bytes.
            const auto richLength = 24U + static_cast<std::uint64_t>(rich->records.size()) * 8U;
            createData(rich->offset, "/IMAGE_RICH_HEADER", richLength);
        }

        const auto& coff = parsed.coff_header();
        const auto& optional = parsed.optional_header();
        const auto ntLength = 24U + static_cast<std::uint64_t>(coff.size_of_optional_header);
        createData(dos.e_lfanew, optional.pe32_plus ? "/PE/IMAGE_NT_HEADERS64" : "/PE/IMAGE_NT_HEADERS32", ntLength);

        const auto sectionTableOffset = coff.file_offset + 20U + coff.size_of_optional_header;
        for (std::size_t index = 0; index < parsed.sections().size(); ++index) {
            createData(sectionTableOffset + index * 40U, "/PE/IMAGE_SECTION_HEADER", 40U);
        }

        const std::array fields{
            telemetry::Field{"recode.pe.header_data.created", static_cast<std::int64_t>(createdCount)},
            telemetry::Field{"recode.pe.header_data.failed", static_cast<std::int64_t>(failedCount)}};
        span.attribute("recode.pe.header_data.created", static_cast<std::int64_t>(createdCount));
        span.attribute("recode.pe.header_data.failed", static_cast<std::int64_t>(failedCount));
        span.result(failedCount == 0 ? "ok" : "partial");
        if (failedCount == 0) {
            telemetry::log(telemetry::Severity::info, "pe_loader", "PE header data initialized", fields);
        } else {
            telemetry::log_required(telemetry::Severity::error, "pe_loader",
                                    "PE header data initialization was partial", fields);
        }
    }

    /// Mirrors DataDirectory.createDirectoryBookmark for each successfully parsed PE directory.
    /// @post Adds source INFO bookmarks in the PE Header category without marking rejected/unsupported directories.
    void seedPeDirectoryBookmarks() {
        telemetry::Span span{"analyzers_new.program.seed_pe_directory_bookmarks", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        std::size_t bookmarkCount = 0;
        try {
            for (const auto& directory : image_->parsed_image().data_directories()) {
                if (!directory.parsed_successfully || directory.index == pe::DirectoryIndex::reserved) continue;

                address::AddressPtr address;
                if (directory.address_is_file_offset) {
                    // The Security directory uses a file offset in Ghidra, unlike every ordinary RVA slot.
                    address = addressFactory_->getDefaultAddressSpace().getAddress(
                        static_cast<std::int64_t>(directory.rva));
                } else {
                    address = imageBase_->addNoWrap(directory.rva);
                }
                if (!address) throw std::out_of_range("PE directory bookmark address is not representable");
                bookmarks_->setBookmark(address, "Info", "PE Header",
                                        std::string(pe::directory_name(directory.index)));
                ++bookmarkCount;
            }
        } catch (...) {
            const std::array fields{
                telemetry::Field{"recode.pe.bookmark.count", static_cast<std::int64_t>(bookmarkCount)},
                telemetry::Field{"recode.pe.bookmark.result", std::string{"error"}}};
            span.attribute("recode.pe.bookmark.count", static_cast<std::int64_t>(bookmarkCount));
            span.fail("PE directory bookmark initialization failed");
            span.result("error");
            telemetry::log_required(telemetry::Severity::error, "pe_loader",
                                    "PE directory bookmark initialization failed", fields);
            throw;
        }

        const std::array fields{
            telemetry::Field{"recode.pe.bookmark.count", static_cast<std::int64_t>(bookmarkCount)}};
        span.attribute("recode.pe.bookmark.count", static_cast<std::int64_t>(bookmarkCount));
        span.result(bookmarkCount == 0 ? "none" : "ok");
        telemetry::log(telemetry::Severity::info, "pe_loader", "PE data-directory bookmarks initialized", fields);
    }

    /// Mirrors ExportDataDirectory.markup for the export header, address/name/ordinal tables, and strings.
    /// @post Defines source-width code units and nonprimary IMPORTED data references for RVA pointer tables.
    void seedPeExportMarkup() {
        telemetry::Span span{"analyzers_new.program.seed_pe_export_markup", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        const auto& parsed = image_->parsed_image();
        const auto& exportDirectory = parsed.exports();
        if (!exportDirectory) {
            span.result("none");
            return;
        }

        std::size_t createdCount = 0;
        std::size_t referenceCount = 0;
        std::size_t failedCount = 0;
        const auto ibo32Type = dataTypes_->resolve(
            std::make_shared<data::InMemoryPeStructureDataType>("/ImageBaseOffset32", 4), nullptr);
        const auto wordType = dataTypes_->resolve(
            std::make_shared<data::InMemoryPeStructureDataType>("/word", 2), nullptr);
        const auto terminatedStringType = dataTypes_->resolve(data::TerminatedStringDataType::dataType, nullptr);
        const auto addData = [&](std::uint64_t rva, const data::DataTypePtr& type, int length) {
            if (createPeLoaderDataUnit(rva, type, length)) ++createdCount;
            else ++failedCount;
        };
        const auto readRva32 = [&](std::uint64_t rva) -> std::optional<std::uint32_t> {
            const auto imageBase = parsed.optional_header().image_base;
            if (rva > std::numeric_limits<std::uint32_t>::max() ||
                rva > std::numeric_limits<std::uint64_t>::max() - imageBase) return std::nullopt;
            const auto bytes = parsed.read_memory(imageBase + rva, 4);
            if (!bytes) return std::nullopt;
            return std::uint32_t(std::uint8_t((*bytes)[0])) |
                   (std::uint32_t(std::uint8_t((*bytes)[1])) << 8) |
                   (std::uint32_t(std::uint8_t((*bytes)[2])) << 16) |
                   (std::uint32_t(std::uint8_t((*bytes)[3])) << 24);
        };
        const auto addDataReference = [&](std::uint64_t sourceRva, std::uint32_t targetRva) {
            if (sourceRva > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) return false;
            const auto from = imageBase_->addNoWrap(static_cast<std::int64_t>(sourceRva));
            const auto to = imageBase_->addNoWrap(static_cast<std::int64_t>(targetRva));
            if (!from || !to) return false;
            const auto reference = references_->addMemoryReference(from, to, symbol::RefType::DATA,
                                                                   symbol::SourceType::DEFAULT, 0);
            if (!reference) return false;
            references_->setPrimary(reference, false);
            symbols_->getPrimarySymbol(to);
            ++referenceCount;
            return true;
        };
        const auto noteReference = [&](bool added) {
            if (!added) ++failedCount;
        };

        std::uint32_t directoryRva = 0;
        for (const auto& directory : parsed.data_directories()) {
            if (directory.index == pe::DirectoryIndex::export_table && directory.parsed_successfully) {
                directoryRva = directory.rva;
                break;
            }
        }
        if (directoryRva == 0 ||
            !createPeStructureDataUnit(directoryRva, "/PE/IMAGE_DIRECTORY_ENTRY_EXPORT", 40)) {
            ++failedCount;
        }

        const auto& exports = *exportDirectory;
        if (exports.name_rva != 0) {
            if (!createPeTerminatedCString(exports.name_rva)) ++failedCount;
        }

        for (std::uint64_t index = 0; index < exports.number_of_functions; ++index) {
            const auto slotRva = std::uint64_t(exports.address_of_functions_rva) + index * 4U;
            addData(slotRva, ibo32Type, 4);
            if (const auto targetRva = readRva32(slotRva)) noteReference(addDataReference(slotRva, *targetRva));
        }
        for (std::uint64_t index = 0; index < exports.number_of_names; ++index) {
            const auto slotRva = std::uint64_t(exports.address_of_name_ordinals_rva) + index * 2U;
            addData(slotRva, wordType, 2);
        }
        for (std::uint64_t index = 0; index < exports.number_of_names; ++index) {
            const auto slotRva = std::uint64_t(exports.address_of_names_rva) + index * 4U;
            addData(slotRva, ibo32Type, 4);
            if (const auto nameRva = readRva32(slotRva)) {
                noteReference(addDataReference(slotRva, *nameRva));
                if (*nameRva != 0 && !createPeTerminatedCString(*nameRva)) ++failedCount;
            }
        }

        const std::array fields{
            telemetry::Field{"recode.pe.export.data_count", static_cast<std::int64_t>(createdCount)},
            telemetry::Field{"recode.pe.export.reference_count", static_cast<std::int64_t>(referenceCount)},
            telemetry::Field{"recode.pe.export.failed_count", static_cast<std::int64_t>(failedCount)}};
        span.attribute("recode.pe.export.data_count", static_cast<std::int64_t>(createdCount));
        span.attribute("recode.pe.export.reference_count", static_cast<std::int64_t>(referenceCount));
        span.attribute("recode.pe.export.failed_count", static_cast<std::int64_t>(failedCount));
        span.result(failedCount == 0 ? "ok" : "partial");
        if (failedCount == 0) {
            telemetry::log(telemetry::Severity::info, "pe_loader", "PE export directory markup initialized", fields);
        } else {
            telemetry::log_required(telemetry::Severity::error, "pe_loader",
                                    "PE export directory markup was partial", fields);
        }
    }

    /// Mirrors ImportDataDirectory.markup for descriptor fields, lookup/IAT thunks, DLL names, and named-import records.
    /// @post Defines source-width code units while preserving ordinal imports and shared INT/IAT pointer identities.
    void seedPeImportMarkup() {
        telemetry::Span span{"analyzers_new.program.seed_pe_import_markup", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        const auto& parsed = image_->parsed_image();
        const auto& descriptors = parsed.imports();
        std::uint32_t directoryRva = 0;
        for (const auto& directory : parsed.data_directories()) {
            if (directory.index == pe::DirectoryIndex::import_table && directory.parsed_successfully) {
                directoryRva = directory.rva;
                break;
            }
        }
        if (directoryRva == 0) {
            span.result("none");
            return;
        }

        std::size_t createdCount = 0;
        std::size_t referenceCount = 0;
        std::size_t failedCount = 0;
        const auto dwordType = dataTypes_->resolve(
            std::make_shared<data::InMemoryPeStructureDataType>("/dword", 4), nullptr);
        const auto wordType = dataTypes_->resolve(
            std::make_shared<data::InMemoryPeStructureDataType>("/word", 2), nullptr);
        const auto qwordType = dataTypes_->resolve(
            std::make_shared<data::InMemoryPeStructureDataType>("/qword", 8), nullptr);
        const auto pointerType = dataTypes_->resolve(
            data::PointerDataType::getPointer(nullptr, *dataTypes_), nullptr);
        const auto addData = [&](std::uint64_t rva, const data::DataTypePtr& type, int length) {
            if (createPeLoaderDataUnit(rva, type, length)) ++createdCount;
            else ++failedCount;
        };

        for (std::size_t descriptorIndex = 0; descriptorIndex < descriptors.size(); ++descriptorIndex) {
            const auto& descriptor = descriptors[descriptorIndex];
            const auto descriptorRva = std::uint64_t(directoryRva) + descriptorIndex * 20U;
            for (std::uint64_t fieldOffset = 0; fieldOffset < 20; fieldOffset += 4) {
                addData(descriptorRva + fieldOffset, dwordType, 4);
            }
            if (!createPeTerminatedCString(descriptor.name_rva)) ++failedCount;

            for (const auto& imported : descriptor.symbols) {
                // An aliased lookup table is the IAT itself and uses the dynamic pointer datatype in nonbinary Programs.
                const bool lookupAliasesIat = imported.int_slot_rva == imported.iat_slot_rva;
                addData(imported.int_slot_rva, lookupAliasesIat ? pointerType : qwordType,
                        lookupAliasesIat ? pointerSize_ : 8);

                // Ghidra leaves a zero-valued IAT cell undefined; its Program importer still retains symbol metadata.
                const auto imageBase = parsed.optional_header().image_base;
                const auto iatBytes = parsed.read_memory(imageBase + imported.iat_slot_rva, 4);
                if (!iatBytes) {
                    ++failedCount;
                } else {
                    const auto lowValue = std::uint32_t(std::uint8_t((*iatBytes)[0])) |
                        (std::uint32_t(std::uint8_t((*iatBytes)[1])) << 8) |
                        (std::uint32_t(std::uint8_t((*iatBytes)[2])) << 16) |
                        (std::uint32_t(std::uint8_t((*iatBytes)[3])) << 24);
                    if (lowValue != 0) addData(imported.iat_slot_rva, pointerType, pointerSize_);
                }

                if (!imported.import_by_name_rva) continue;
                addData(*imported.import_by_name_rva, wordType, 2);
                if (*imported.import_by_name_rva > std::numeric_limits<std::uint32_t>::max() - 2U ||
                    !createPeTerminatedCString(std::uint64_t(*imported.import_by_name_rva) + 2U)) {
                    ++failedCount;
                }
            }
        }

        const std::array fields{
            telemetry::Field{"recode.pe.import.data_count", static_cast<std::int64_t>(createdCount)},
            telemetry::Field{"recode.pe.import.failed_count", static_cast<std::int64_t>(failedCount)}};
        span.attribute("recode.pe.import.descriptor_count", static_cast<std::int64_t>(descriptors.size()));
        span.attribute("recode.pe.import.data_count", static_cast<std::int64_t>(createdCount));
        span.attribute("recode.pe.import.failed_count", static_cast<std::int64_t>(failedCount));
        span.result(failedCount == 0 ? "ok" : "partial");
        if (failedCount == 0) {
            telemetry::log(telemetry::Severity::info, "pe_loader", "PE import directory markup initialized", fields);
        } else {
            telemetry::log_required(telemetry::Severity::error, "pe_loader",
                                    "PE import directory markup was partial", fields);
        }
    }

    /// Mirrors ResourceDataDirectory.markup for the validated resource directory tree and common payload types.
    /// @post Creates resource directory/entry/data-entry units, resource labels, and counted PascalUnicode strings.
    void seedPeResourceMarkup() {
        telemetry::Span span{"analyzers_new.program.seed_pe_resource_markup", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        const auto& parsed = image_->parsed_image();
        const auto& resources = parsed.resources();
        const pe::DataDirectory* resourceSlot = nullptr;
        for (const auto& directory : parsed.data_directories()) {
            if (directory.index == pe::DirectoryIndex::resource_table && directory.parsed_successfully) {
                resourceSlot = &directory;
                break;
            }
        }
        if (!resourceSlot || !resources) {
            span.result("none");
            return;
        }

        std::size_t nodeCount = 0;
        std::size_t entryCount = 0;
        std::size_t dataCount = 0;
        std::size_t labelCount = 0;
        std::size_t failedCount = 0;
        const auto imageBase = parsed.optional_header().image_base;
        const auto readU16 = [&](std::uint64_t rva) -> std::optional<std::uint16_t> {
            if (rva > std::numeric_limits<std::uint64_t>::max() - imageBase) return std::nullopt;
            const auto bytes = parsed.read_memory(imageBase + rva, 2);
            if (!bytes) return std::nullopt;
            return std::uint16_t(std::uint8_t((*bytes)[0])) |
                   (std::uint16_t(std::uint8_t((*bytes)[1])) << 8);
        };
        const auto readU32 = [&](std::uint64_t rva) -> std::optional<std::uint32_t> {
            if (rva > std::numeric_limits<std::uint64_t>::max() - imageBase) return std::nullopt;
            const auto bytes = parsed.read_memory(imageBase + rva, 4);
            if (!bytes) return std::nullopt;
            return std::uint32_t(std::uint8_t((*bytes)[0])) |
                   (std::uint32_t(std::uint8_t((*bytes)[1])) << 8) |
                   (std::uint32_t(std::uint8_t((*bytes)[2])) << 16) |
                   (std::uint32_t(std::uint8_t((*bytes)[3])) << 24);
        };
        const auto rootRelativeU16 = [&](std::uint64_t relative) -> std::optional<std::uint16_t> {
            if (relative > resourceSlot->size || 2U > resourceSlot->size - relative) return std::nullopt;
            return readU16(std::uint64_t(resourceSlot->rva) + relative);
        };
        const auto rootRelativeU32 = [&](std::uint64_t relative) -> std::optional<std::uint32_t> {
            if (relative > resourceSlot->size || 4U > resourceSlot->size - relative) return std::nullopt;
            return readU32(std::uint64_t(resourceSlot->rva) + relative);
        };

        std::unordered_set<std::uint32_t> visitedDirectories;
        std::function<void(std::uint32_t, std::uint32_t)> markupDirectory;
        markupDirectory = [&](std::uint32_t relative, std::uint32_t depth) {
            if (depth > 128 || relative > resourceSlot->size || 16U > resourceSlot->size - relative) {
                ++failedCount;
                return;
            }
            // The Java loader's directory map suppresses repeated nodes as well as recursive cycles.
            if (!visitedDirectories.insert(relative).second) return;
            if (!createPeStructureDataUnit(std::uint64_t(resourceSlot->rva) + relative,
                                           "/PE/IMAGE_RESOURCE_DIRECTORY", 16)) {
                ++failedCount;
            } else {
                ++nodeCount;
            }
            const auto namedCount = rootRelativeU16(std::uint64_t(relative) + 12U);
            const auto idCount = rootRelativeU16(std::uint64_t(relative) + 14U);
            if (!namedCount || !idCount) {
                ++failedCount;
                return;
            }
            const auto count = std::uint32_t(*namedCount) + *idCount;
            if (count > (resourceSlot->size - relative - 16U) / 8U) {
                ++failedCount;
                return;
            }
            for (std::uint32_t index = 0; index < count; ++index) {
                const auto entryRelative = std::uint64_t(relative) + 16U + std::uint64_t(index) * 8U;
                const auto rawName = rootRelativeU32(entryRelative);
                const auto rawTarget = rootRelativeU32(entryRelative + 4U);
                if (!rawName || !rawTarget) {
                    ++failedCount;
                    continue;
                }
                if (!createPeStructureDataUnit(std::uint64_t(resourceSlot->rva) + entryRelative,
                                               "/PE/IMAGE_RESOURCE_DIRECTORY_ENTRY", 8)) {
                    ++failedCount;
                } else {
                    ++entryCount;
                }

                if ((*rawName & 0x80000000U) != 0) {
                    const auto nameRelative = *rawName & 0x7fffffffU;
                    if (const auto nameLength = rootRelativeU16(nameRelative); nameLength && *nameLength != 0) {
                        const auto nameBytes = 2U + std::uint64_t(*nameLength) * 2U;
                        if (nameBytes > resourceSlot->size - nameRelative ||
                            !createPeStructureDataUnit(std::uint64_t(resourceSlot->rva) + nameRelative,
                                "/PE/IMAGE_RESOURCE_DIR_STRING_U_" + std::to_string(*nameLength * 2U), nameBytes)) {
                            ++failedCount;
                        } else {
                            ++dataCount;
                        }
                    }
                }

                // The resource entry flag distinguishes a child directory offset from an IMAGE_RESOURCE_DATA_ENTRY.
                if ((*rawTarget & 0x80000000U) != 0) {
                    markupDirectory(*rawTarget & 0x7fffffffU, depth + 1U);
                } else {
                    const auto dataRelative = *rawTarget;
                    if (dataRelative > resourceSlot->size || 16U > resourceSlot->size - dataRelative ||
                        !createPeStructureDataUnit(std::uint64_t(resourceSlot->rva) + dataRelative,
                                                   "/PE/IMAGE_RESOURCE_DATA_ENTRY", 16)) {
                        ++failedCount;
                    } else {
                        ++dataCount;
                    }
                }
            }
        };
        markupDirectory(0, 0);

        const std::array<std::string_view, 25> predefinedResourceNames{
            "0", "Cursor", "Bitmap", "Icon", "Menu", "Dialog", "StringTable", "FontDir", "Font",
            "Accelerator", "RC_Data", "MessageTable", "GroupCursor", "13", "GroupIcon", "15", "Version",
            "DialogInclude", "18", "PlugAndPlay", "VXD", "ANI_Cursor", "ANI_Icon", "HTML", "Manifest"};
        const auto resourceComponentName = [&](const pe::ResourceIdentifier& identifier, std::size_t pathIndex) {
            if (identifier.named) return identifier.name;
            if (pathIndex == 0 && identifier.id < predefinedResourceNames.size())
                return std::string(predefinedResourceNames[identifier.id]);
            return std::format("{:x}", identifier.id);
        };
        for (const auto& leaf : resources->leaves) {
            std::string resourceName{"Rsrc"};
            for (std::size_t index = 0; index < leaf.path.size(); ++index) {
                resourceName.push_back('_');
                resourceName += resourceComponentName(leaf.path[index], index);
            }
            if (const auto address = imageBase_->addNoWrap(leaf.data_rva)) {
                try {
                    symbols_->createLabel(address, resourceName, symbol::SourceType::IMPORTED);
                    ++labelCount;
                } catch (const std::exception&) {
                    ++failedCount;
                }
            } else {
                ++failedCount;
            }

            const auto typeId = leaf.type.named ? 0U : leaf.type.id;
            if (typeId == 6U) {
                auto stringRva = std::uint64_t(leaf.data_rva);
                for (std::size_t stringIndex = 0; stringIndex < 16; ++stringIndex) {
                    const auto codeUnits = readU16(stringRva);
                    if (!codeUnits) {
                        ++failedCount;
                        break;
                    }
                    const auto byteLength = 2U + std::uint64_t(*codeUnits) * 2U;
                    if (!createPePascalUnicodeDataUnit(stringRva)) {
                        ++failedCount;
                        break;
                    }
                    ++dataCount;
                    stringRva += byteLength;
                }
            } else if (leaf.size != 0) {
                std::string pathName;
                if (typeId == 4U) pathName = "/MenuResource";
                else if (typeId == 5U) pathName = "/DialogResource";
                else pathName = "/byte[" + std::to_string(leaf.size) + "]";
                if (!createPeStructureDataUnit(leaf.data_rva, std::move(pathName), leaf.size)) ++failedCount;
                else ++dataCount;
            }
        }

        const std::array fields{
            telemetry::Field{"recode.pe.resource.node_count", static_cast<std::int64_t>(nodeCount)},
            telemetry::Field{"recode.pe.resource.entry_count", static_cast<std::int64_t>(entryCount)},
            telemetry::Field{"recode.pe.resource.data_count", static_cast<std::int64_t>(dataCount)},
            telemetry::Field{"recode.pe.resource.label_count", static_cast<std::int64_t>(labelCount)},
            telemetry::Field{"recode.pe.resource.failed_count", static_cast<std::int64_t>(failedCount)}};
        span.attribute("recode.pe.resource.leaf_count", static_cast<std::int64_t>(resources->leaves.size()));
        span.attribute("recode.pe.resource.node_count", static_cast<std::int64_t>(nodeCount));
        span.attribute("recode.pe.resource.entry_count", static_cast<std::int64_t>(entryCount));
        span.attribute("recode.pe.resource.data_count", static_cast<std::int64_t>(dataCount));
        span.attribute("recode.pe.resource.failed_count", static_cast<std::int64_t>(failedCount));
        span.result(failedCount == 0 ? "ok" : "partial");
        if (failedCount == 0) {
            telemetry::log(telemetry::Severity::info, "pe_loader", "PE resource markup initialized", fields);
        } else {
            telemetry::log_required(telemetry::Severity::error, "pe_loader", "PE resource markup was partial", fields);
        }
    }

    /// Mirrors AMD64 ExceptionDataDirectory.markup for runtime-function rows and their referenced unwind structures.
    /// @post Creates one 12-byte row per parsed runtime function and one deduplicated PEx64_UnwindInfo data unit per RVA.
    void seedPeExceptionMarkup() {
        telemetry::Span span{"analyzers_new.program.seed_pe_exception_markup", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        const auto& parsed = image_->parsed_image();
        const auto& functions = parsed.exception_functions();
        std::uint32_t directoryRva = 0;
        for (const auto& directory : parsed.data_directories()) {
            if (directory.index == pe::DirectoryIndex::exception_table && directory.parsed_successfully) {
                directoryRva = directory.rva;
                break;
            }
        }
        if (directoryRva == 0 || functions.empty()) {
            span.result("none");
            return;
        }

        std::size_t rowCount = 0;
        std::size_t unwindCount = 0;
        std::size_t failedCount = 0;
        std::unordered_set<pe::Rva> unwinds;
        const auto imageBase = parsed.optional_header().image_base;
        for (std::size_t index = 0; index < functions.size(); ++index) {
            const auto rowRva = std::uint64_t(directoryRva) + index * 12U;
            if (!createPeStructureDataUnit(rowRva, "/PE/_IMAGE_RUNTIME_FUNCTION_ENTRY", 12)) ++failedCount;
            else ++rowCount;

            const auto unwindRva = functions[index].unwind_info_rva;
            if (unwindRva == 0 || functions[index].packed_unwind_data || !unwinds.insert(unwindRva).second) continue;
            if (unwindRva > std::numeric_limits<std::uint64_t>::max() - imageBase) {
                ++failedCount;
                continue;
            }
            const auto header = parsed.read_memory(imageBase + unwindRva, 4);
            if (!header) {
                ++failedCount;
                continue;
            }
            const auto flags = static_cast<std::uint8_t>(std::uint8_t((*header)[0]) >> 3U);
            const auto codeCount = static_cast<std::uint8_t>((*header)[2]);
            const bool hasHandler = (flags & 0x03U) != 0;
            const bool hasChain = (flags & 0x04U) != 0;
            // Handler and chain tuples are DWORD-aligned after the two-byte unwind-code records.
            const auto alignedCodeCount = hasHandler || hasChain
                ? (std::uint64_t(codeCount) + 1U) & ~std::uint64_t{1U}
                : std::uint64_t(codeCount);
            const auto unwindLength = 4U + alignedCodeCount * 2U +
                (hasChain ? 12U : (hasHandler ? 4U : 0U));
            if (!createPeStructureDataUnit(unwindRva, "/PEx64_UnwindInfo", unwindLength)) ++failedCount;
            else ++unwindCount;
        }

        const std::array fields{
            telemetry::Field{"recode.pe.exception.row_count", static_cast<std::int64_t>(rowCount)},
            telemetry::Field{"recode.pe.exception.unwind_count", static_cast<std::int64_t>(unwindCount)},
            telemetry::Field{"recode.pe.exception.failed_count", static_cast<std::int64_t>(failedCount)}};
        span.attribute("recode.pe.exception.function_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.pe.exception.row_count", static_cast<std::int64_t>(rowCount));
        span.attribute("recode.pe.exception.unwind_count", static_cast<std::int64_t>(unwindCount));
        span.attribute("recode.pe.exception.failed_count", static_cast<std::int64_t>(failedCount));
        span.result(failedCount == 0 ? "ok" : "partial");
        if (failedCount == 0) {
            telemetry::log(telemetry::Severity::info, "pe_loader", "PE exception directory markup initialized", fields);
        } else {
            telemetry::log_required(telemetry::Severity::error, "pe_loader",
                                    "PE exception directory markup was partial", fields);
        }
    }

    /// Mirrors BaseRelocationDataDirectory.markup for each relocation block header and its TypeOffset words.
    /// @post Defines the encoded relocation table as `/PE/IMAGE_BASE_RELOCATION` and `/word` data units without applying fixes.
    void seedPeRelocationMarkup() {
        telemetry::Span span{"analyzers_new.program.seed_pe_relocation_markup", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        const auto& parsed = image_->parsed_image();
        const auto& blocks = parsed.relocations();
        std::uint32_t directoryRva = 0;
        for (const auto& directory : parsed.data_directories()) {
            if (directory.index == pe::DirectoryIndex::base_relocation_table && directory.parsed_successfully) {
                directoryRva = directory.rva;
                break;
            }
        }
        if (directoryRva == 0 || blocks.empty()) {
            span.result("none");
            return;
        }

        std::size_t blockCount = 0;
        std::size_t entryCount = 0;
        std::size_t failedCount = 0;
        std::uint64_t blockOffset = 0;
        for (const auto& block : blocks) {
            const auto blockRva = std::uint64_t(directoryRva) + blockOffset;
            if (block.block_size < 8 ||
                !createPeStructureDataUnit(blockRva, "/PE/IMAGE_BASE_RELOCATION", 8)) {
                ++failedCount;
            } else {
                ++blockCount;
            }
            for (std::size_t index = 0; index < block.entries.size(); ++index) {
                const auto entryRva = blockRva + 8U + index * 2U;
                if (!createPeStructureDataUnit(entryRva, "/word", 2)) ++failedCount;
                else ++entryCount;
            }
            blockOffset += block.block_size;
        }

        const std::array fields{
            telemetry::Field{"recode.pe.relocation.block_count", static_cast<std::int64_t>(blockCount)},
            telemetry::Field{"recode.pe.relocation.entry_count", static_cast<std::int64_t>(entryCount)},
            telemetry::Field{"recode.pe.relocation.failed_count", static_cast<std::int64_t>(failedCount)}};
        span.attribute("recode.pe.relocation.block_count", static_cast<std::int64_t>(blockCount));
        span.attribute("recode.pe.relocation.entry_count", static_cast<std::int64_t>(entryCount));
        span.attribute("recode.pe.relocation.failed_count", static_cast<std::int64_t>(failedCount));
        span.result(failedCount == 0 ? "ok" : "partial");
        if (failedCount == 0) {
            telemetry::log(telemetry::Severity::info, "pe_loader", "PE base-relocation markup initialized", fields);
        } else {
            telemetry::log_required(telemetry::Severity::error, "pe_loader",
                                    "PE base-relocation markup was partial", fields);
        }
    }

    /// Mirrors DebugDataDirectory.markup for fixed debug records and recognized CodeView PDB payloads.
    /// @post Defines IMAGE_DEBUG_DIRECTORY rows and source PDB structure extents at their mapped data RVAs.
    void seedPeDebugMarkup() {
        telemetry::Span span{"analyzers_new.program.seed_pe_debug_markup", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        const auto& parsed = image_->parsed_image();
        const auto& entries = parsed.debug_entries();
        std::uint32_t directoryRva = 0;
        for (const auto& directory : parsed.data_directories()) {
            if (directory.index == pe::DirectoryIndex::debug && directory.parsed_successfully) {
                directoryRva = directory.rva;
                break;
            }
        }
        if (directoryRva == 0 || entries.empty()) {
            span.result("none");
            return;
        }

        std::size_t recordCount = 0;
        std::size_t payloadCount = 0;
        std::size_t failedCount = 0;
        for (std::size_t index = 0; index < entries.size(); ++index) {
            const auto& entry = entries[index];
            if (entry.size_of_data == 0) continue;
            const auto recordRva = std::uint64_t(directoryRva) + index * 28U;
            if (!createPeStructureDataUnit(recordRva, "/PE/IMAGE_DEBUG_DIRECTORY", 28)) ++failedCount;
            else ++recordCount;

            if (entry.address_of_raw_data == 0) continue;
            if (entry.type == pe::DebugType::code_view && entry.code_view) {
                const auto& codeView = *entry.code_view;
                std::string pathName;
                std::uint64_t length = 0;
                if (codeView.signature == "RSDS") {
                    // Ghidra's PdbInfoDotNet signature is RSDS; its structure is signature, GUID, age, and path bytes.
                    pathName = "/PDB/DotNetPdbInfo";
                    length = 24U + codeView.path.size();
                } else if (codeView.signature == "NB10") {
                    pathName = "/PDB/PdbInfo";
                    length = 16U + codeView.path.size();
                }
                if (!pathName.empty()) {
                    if (!createPeStructureDataUnit(entry.address_of_raw_data, std::move(pathName), length)) ++failedCount;
                    else ++payloadCount;
                }
            } else if (entry.type == pe::DebugType::misc) {
                if (!createPeStructureDataUnit(entry.address_of_raw_data, "/PE/IMAGE_DEBUG_MISC",
                                               entry.size_of_data)) ++failedCount;
                else ++payloadCount;
            } else if (entry.type == pe::DebugType::coff) {
                if (!createPeStructureDataUnit(entry.address_of_raw_data, "/PE/IMAGE_COFF_SYMBOLS_HEADER", 32))
                    ++failedCount;
                else ++payloadCount;
            }
        }

        const std::array fields{
            telemetry::Field{"recode.pe.debug.record_count", static_cast<std::int64_t>(recordCount)},
            telemetry::Field{"recode.pe.debug.payload_count", static_cast<std::int64_t>(payloadCount)},
            telemetry::Field{"recode.pe.debug.failed_count", static_cast<std::int64_t>(failedCount)}};
        span.attribute("recode.pe.debug.directory_count", static_cast<std::int64_t>(entries.size()));
        span.attribute("recode.pe.debug.record_count", static_cast<std::int64_t>(recordCount));
        span.attribute("recode.pe.debug.payload_count", static_cast<std::int64_t>(payloadCount));
        span.attribute("recode.pe.debug.failed_count", static_cast<std::int64_t>(failedCount));
        span.result(failedCount == 0 ? "ok" : "partial");
        if (failedCount == 0) {
            telemetry::log(telemetry::Severity::info, "pe_loader", "PE debug directory markup initialized", fields);
        } else {
            telemetry::log_required(telemetry::Severity::error, "pe_loader", "PE debug directory markup was partial",
                                    fields);
        }
    }

    /// Mirrors the references created by PE typed pointer fields and the loader's imported-address tables.
    /// @post Adds DEFAULT data edges from optional/section headers and exception records with source primary state.
    void seedPeLoaderReferences() {
        telemetry::Span span{"analyzers_new.program.seed_pe_loader_references", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        const auto& parsed = image_->parsed_image();
        const auto& optional = parsed.optional_header();
        const auto& coff = parsed.coff_header();
        std::size_t createdCount = 0;
        std::size_t resolvedSymbolCount = 0;
        std::size_t failedCount = 0;
        const auto addDefaultReference = [&](std::uint64_t sourceRva, std::uint64_t targetRva, bool primary = true) {
            if (sourceRva > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
                targetRva > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
                ++failedCount;
                return;
            }
            const auto from = imageBase_->addNoWrap(static_cast<std::int64_t>(sourceRva));
            const auto to = imageBase_->addNoWrap(static_cast<std::int64_t>(targetRva));
            if (!from || !to) {
                ++failedCount;
                return;
            }
            const auto reference = references_->addMemoryReference(from, to, symbol::RefType::DATA,
                                                                   symbol::SourceType::DEFAULT, 0);
            if (!reference) {
                ++failedCount;
                return;
            }
            references_->setPrimary(reference, primary);
            if (symbols_->getPrimarySymbol(to)) ++resolvedSymbolCount;
            ++createdCount;
        };

        // AddressOfEntryPoint, BaseOfCode, and ImageBase are ImageBaseOffset fields in PE optional headers.
        // Ghidra's optional-header ImageBaseOffset fields include entry point, BaseOfCode, and preferred ImageBase.
        if (optional.address_of_entry_point != 0)
            addDefaultReference(optional.file_offset + 16U, optional.address_of_entry_point);
        if (optional.base_of_code != 0)
            addDefaultReference(optional.file_offset + 20U, optional.base_of_code);
        addDefaultReference(optional.file_offset + 24U, 0);

        // Non-security IMAGE_DATA_DIRECTORY addresses are RVAs; the security slot is a file offset instead.
        // The PE32/PE32+ fixed fields place the RVA array at different offsets; security is file-relative, not an RVA.
        const auto directoryOffset = optional.file_offset + (optional.pe32_plus ? 112U : 96U);
        for (const auto& directory : optional.data_directories) {
            if (directory.rva != 0 && !directory.address_is_file_offset)
                addDefaultReference(directoryOffset + std::uint64_t(directory.index_raw) * 8U, directory.rva);
        }

        // IMAGE_SECTION_HEADER.VirtualAddress is an image-base-relative field at byte offset 12 in each record.
        const auto sectionTableOffset = coff.file_offset + 20U + coff.size_of_optional_header;
        for (std::size_t index = 0; index < parsed.sections().size(); ++index) {
            const auto& section = parsed.sections()[index];
            if (section.aligned_virtual_address != 0)
                addDefaultReference(sectionTableOffset + index * 40U + 12U, section.aligned_virtual_address);
        }

        // Export data-structure IBO32 components create primary default references before its table cells.
        if (const auto& exports = parsed.exports(); exports) {
            for (const auto& directory : parsed.data_directories()) {
                if (directory.index != pe::DirectoryIndex::export_table || !directory.parsed_successfully) continue;
                const std::array<std::pair<std::uint64_t, std::uint32_t>, 4> fields{{
                    {std::uint64_t(directory.rva) + 12U, exports->name_rva},
                    {std::uint64_t(directory.rva) + 28U, exports->address_of_functions_rva},
                    {std::uint64_t(directory.rva) + 32U, exports->address_of_names_rva},
                    {std::uint64_t(directory.rva) + 36U, exports->address_of_name_ordinals_rva}}};
                for (const auto& [sourceRva, targetRva] : fields)
                    if (targetRva != 0) addDefaultReference(sourceRva, targetRva);
                break;
            }
        }

        std::uint32_t exceptionRva = 0;
        for (const auto& directory : parsed.data_directories()) {
            if (directory.index == pe::DirectoryIndex::exception_table && directory.parsed_successfully) {
                exceptionRva = directory.rva;
                break;
            }
        }
        // AMD64 RUNTIME_FUNCTION has image-relative BeginAddress and UnwindInfoAddressOrData, but a scalar EndAddress.
        for (std::size_t index = 0; exceptionRva != 0 && index < parsed.exception_functions().size(); ++index) {
            const auto& function = parsed.exception_functions()[index];
            const auto functionRowRva = std::uint64_t(exceptionRva) + index * 12U;
            if (function.begin_rva != 0) addDefaultReference(functionRowRva, function.begin_rva);
            if (function.unwind_info_rva != 0)
                addDefaultReference(functionRowRva + 8U, function.unwind_info_rva);
        }

        const std::array fields{
            telemetry::Field{"recode.pe.reference.count", static_cast<std::int64_t>(createdCount)},
            telemetry::Field{"recode.pe.reference.resolved_symbol_count", static_cast<std::int64_t>(resolvedSymbolCount)},
            telemetry::Field{"recode.pe.reference.failed_count", static_cast<std::int64_t>(failedCount)}};
        span.attribute("recode.pe.reference.count", static_cast<std::int64_t>(createdCount));
        span.attribute("recode.pe.reference.resolved_symbol_count", static_cast<std::int64_t>(resolvedSymbolCount));
        span.attribute("recode.pe.reference.failed_count", static_cast<std::int64_t>(failedCount));
        span.result(failedCount == 0 ? "ok" : "partial");
        if (failedCount == 0) {
            telemetry::log(telemetry::Severity::info, "pe_loader", "PE loader data references initialized", fields);
        } else {
            telemetry::log_required(telemetry::Severity::error, "pe_loader", "PE loader data references were partial",
                                    fields);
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
        seedPeHeaderData();
        seedPeDirectoryBookmarks();
        seedPeExportMarkup();
        seedPeImportMarkup();
        seedPeResourceMarkup();
        seedPeExceptionMarkup();
        seedPeRuntimeFunctions();
        seedPeRelocationMarkup();
        seedPeDebugMarkup();
        seedPeSymbols();
        seedPeLoaderReferences();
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
