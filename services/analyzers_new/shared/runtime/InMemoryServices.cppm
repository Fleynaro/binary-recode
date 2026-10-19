// Module purpose: supply concrete metadata, context and side-table services consumed by an in-memory PE Program.
// These adapters keep the analyzer-facing model useful beyond byte decoding: compiler widths come from PE metadata,
// registers resolve through Sleigh storage, processor context is address-ranged, and mutable collections retain values.
export module analyzers_new.runtime:InMemoryServices;
import std;
import analyzers_new.model;
import recode.service.pe_loader;
import recode.service.sleigh;

export namespace ghidra::program::model::data {

/// Immutable x86 Windows data organization derived from PE32/PE32+ headers.
class InMemoryDataOrganization final : public DataOrganization {
    /// Pointer-width bytes supplied by the parsed PE optional header.
    int pointerSize_;
public:
    /// Construct widths for one little-endian PE target.
    /// @param pointerSize PE32 (4) or PE32+ (8) pointer size.
    explicit InMemoryDataOrganization(int pointerSize) : pointerSize_(pointerSize) {
        if (pointerSize_ != 4 && pointerSize_ != 8) throw std::invalid_argument("Unsupported PE pointer size");
    }
    /// Windows x86 PE files are little-endian.
    /// @return False for the PE formats accepted by this runtime.
    bool isBigEndian() const override { return false; }
    /// Return target pointer storage width.
    /// @return Four bytes for PE32 or eight for PE32+.
    int getPointerSize() const override { return pointerSize_; }
    /// Windows x86 uses unshifted pointers.
    /// @return Zero, disabling shifted-pointer decoding.
    int getPointerShift() const override { return 0; }
    /// Return the x86 Windows `wchar_t` width.
    /// @return Two bytes, matching the target ABI rather than host wchar_t.
    int getWideCharSize() const override { return 2; }
    /// Return the target C `char` width.
    /// @return One byte.
    int getCharSize() const override { return 1; }
};

/// Program-owned type identity store with source equivalence-based canonicalization.
class InMemoryDataTypeManager final : public DataTypeManager {
    /// Compiler widths shared with the owning language/compiler specification.
    DataOrganization* organization_;
    /// Resolved type identities retained for the program lifetime.
    std::vector<DataTypePtr> types_;
public:
    /// Construct against the Program compiler organization.
    /// @param organization Long-lived owner of target type-width rules.
    explicit InMemoryDataTypeManager(DataOrganization& organization) : organization_(&organization) {}
    /// Return the shared target organization.
    /// @return Program-owned compiler data widths.
    DataOrganization& getDataOrganization() const override { return *organization_; }
    /// Canonicalize equivalent type descriptors.
    /// @param dataType Requested source descriptor.
    /// @param handler Source conflict handler; only null is implemented by this adapter.
    /// @return Retained equivalent or newly adopted descriptor.
    DataTypePtr resolve(const DataTypePtr& dataType, std::nullptr_t handler) override {
        if (handler != nullptr) throw std::logic_error("Non-null DataType conflict handlers are unsupported");
        return addDataType(dataType, nullptr);
    }
    /// Adopt a type unless an equivalent descriptor is already registered.
    /// @param dataType Requested source descriptor.
    /// @param handler Source conflict handler; only null is implemented by this adapter.
    /// @return Canonical descriptor retained by this manager.
    DataTypePtr addDataType(const DataTypePtr& dataType, std::nullptr_t handler) override {
        if (!dataType) throw std::invalid_argument("Cannot register a null data type");
        if (handler != nullptr) throw std::logic_error("Non-null DataType conflict handlers are unsupported");
        for (const auto& type : types_) if (type->isEquivalent(dataType)) return type;
        types_.push_back(dataType);
        return dataType;
    }
};

} // namespace ghidra::program::model::data

export namespace ghidra::program::model::lang {

/// Immutable source compiler description for Windows x86 PE programs.
class InMemoryCompilerDescription final : public CompilerSpecDescription {
public:
    /// Return the Windows ABI compiler identifier.
    /// @return Value-equivalent source compiler ID.
    CompilerSpecID getCompilerSpecID() const override { return CompilerSpecID{"windows"}; }
    /// Return the original compiler-spec name.
    /// @return Stable Windows compiler label.
    std::string getCompilerSpecName() const override { return "windows"; }
    /// Return the profile's semantic provenance.
    /// @return Text identifying PE-derived ABI defaults.
    std::string getSource() const override { return "PE optional-header ABI metadata"; }
};

/// Source compiler profile owning PE data organization and stack-register lookup.
class InMemoryCompilerSpec final : public CompilerSpec {
    /// Windows ABI identity.
    CompilerSpecID id_{"windows"};
    /// Stable description exposed to source language predicates.
    InMemoryCompilerDescription description_;
    /// PE-derived target type widths.
    data::DataOrganization* organization_;
    /// Source-backed compiler resource registry shared for this Program lifetime.
    std::shared_ptr<PcodeInjectLibrary> injects_;
    /// Deferred language register lookup avoids construction-order cycles.
    std::function<RegisterPtr()> stackPointer_;
public:
    /// Construct a source compiler view with deferred register ownership.
    /// @param organization Program-owned target layout.
    /// @param stackPointer Resolver returning ESP/RSP from the owning Language.
    /// @param injects Parsed processor/compiler fixup registry loaded from Ghidra resources.
    InMemoryCompilerSpec(data::DataOrganization& organization, std::function<RegisterPtr()> stackPointer,
                         std::shared_ptr<PcodeInjectLibrary> injects)
        : organization_(&organization), injects_(std::move(injects)), stackPointer_(std::move(stackPointer)) {
        if (!injects_) throw std::invalid_argument("In-memory compiler profile requires a parsed injection registry");
    }
    /// Return Windows compiler identity.
    /// @return Value-equivalent compiler ID.
    CompilerSpecID getCompilerSpecID() const override { return id_; }
    /// Return the stable compiler description.
    /// @return Program-owned source description.
    CompilerSpecDescription& getCompilerSpecDescription() const override { return const_cast<InMemoryCompilerDescription&>(description_); }
    /// Return target type widths.
    /// @return Program-owned data organization.
    data::DataOrganization& getDataOrganization() const override { return *organization_; }
    /// Return call-fixup payload lookup.
    /// @return Program-owned empty PE profile registry.
    PcodeInjectLibrary& getPcodeInjectLibrary() const override { return *injects_; }
    /// Resolve the platform stack pointer lazily through Sleigh register storage.
    /// @return RSP for PE32+, ESP for PE32, or null when the loaded SLA omits it.
    RegisterPtr getStackPointer() const override { return stackPointer_ ? stackPointer_() : nullptr; }
};

/// Sleigh-backed x86 language descriptor with lazy canonical register materialization.
class InMemoryLanguage final : public Language {
    /// Loaded compiled language identity derived from PE machine/bitness.
    LanguageID id_;
    /// Exact language processor registry object.
    const Processor* processor_;
    /// Address namespaces shared with Program memory and p-code materialization.
    address::AddressFactory* addressFactory_;
    /// Loaded decoder used to resolve register storage by source name/range.
    std::shared_ptr<recode::services::sleigh::SleighService> sleigh_;
    /// Compiler specification associated with this PE target.
    CompilerSpec* compiler_;
    /// Lazy register cache preserves object identity across repeated queries.
    mutable std::map<std::string, RegisterPtr, std::less<>> registers_;
    /// Published register values retained in source lookup order.
    mutable std::vector<RegisterPtr> registerOrder_;
    /// Parsed pointer width used for PC/SP alias resolution.
    int pointerSize_;

    /// Resolve and retain an SLA register by its canonical name.
    /// @param name Exact register name from decoder or analyzer.
    /// @return Stable register object or null when SLA has no such storage.
    RegisterPtr ensureRegister(std::string_view name) const {
        if (const auto found = registers_.find(name); found != registers_.end()) return found->second;
        if (!sleigh_) return nullptr;
        const auto storage = sleigh_->register_storage(name);
        if (!storage) return nullptr;
        auto* space = addressFactory_->getAddressSpace(storage->space.name());
        if (!space || storage->offset > std::uint64_t(std::numeric_limits<std::int64_t>::max()) || storage->size == 0)
            return nullptr;
        auto addressValue = space->getAddress(static_cast<std::int64_t>(storage->offset));
        const auto storageEnd = storage->offset + storage->size;
        for (const auto& known : registerOrder_) {
            const auto knownSpace = known->getAddress()->getAddressSpace().getName();
            const auto knownStart = std::uint64_t(known->getAddress()->getOffset());
            const auto knownEnd = knownStart + static_cast<std::uint64_t>(known->getNumBytes());
            if (knownSpace == storage->space.name() && knownStart == storage->offset && knownEnd == storageEnd) {
                known->addAlias(std::string(name));
                registers_.emplace(std::string(name), known);
                return known;
            }
        }
        std::int32_t flags = Register::TYPE_NONE;
        if (name == "RIP" || name == "EIP") flags |= Register::TYPE_PC;
        if (name == "RSP" || name == "ESP") flags |= Register::TYPE_SP;
        auto value = std::make_shared<Register>(std::string(name), std::string(name), addressValue,
                                                static_cast<std::int32_t>(storage->size), false, flags);
        RegisterPtr closestParent;
        for (const auto& known : registerOrder_) {
            if (known->getAddress()->getAddressSpace().getName() != storage->space.name()) continue;
            const auto knownStart = std::uint64_t(known->getAddress()->getOffset());
            const auto knownEnd = knownStart + static_cast<std::uint64_t>(known->getNumBytes());
            if (knownStart <= storage->offset && knownEnd >= storageEnd &&
                (!closestParent || known->getNumBytes() < closestParent->getNumBytes())) closestParent = known;
        }
        // Sleigh resolves registers lazily, so each new descriptor is linked to the closest already-known
        // containing register; a later wider parent adopts only existing roots and propagates base masks.
        if (closestParent) {
            value->setParent(closestParent);
            auto children = closestParent->getChildRegisters();
            children.push_back(value);
            closestParent->setChildRegisters(std::move(children));
        } else {
            std::vector<RegisterPtr> children;
            for (const auto& known : registerOrder_) {
                if (known->getAddress()->getAddressSpace().getName() != storage->space.name() ||
                    known->getBaseRegister() != known) continue;
                const auto knownStart = std::uint64_t(known->getAddress()->getOffset());
                const auto knownEnd = knownStart + static_cast<std::uint64_t>(known->getNumBytes());
                if (storage->offset <= knownStart && storageEnd >= knownEnd) children.push_back(known);
            }
            if (!children.empty()) value->setChildRegisters(std::move(children));
        }
        registers_.emplace(std::string(name), value);
        registerOrder_.push_back(value);
        return value;
    }

public:
    /// Construct a PE-derived Sleigh language identity.
    /// @param addressFactory Program-owned PE and register spaces.
    /// @param sleigh Loaded decoder resolving the exact matching register storage.
    /// @param pointerSize PE pointer width in bytes.
    /// @param compiler Program-owned compiler profile.
    InMemoryLanguage(address::AddressFactory& addressFactory,
                     std::shared_ptr<recode::services::sleigh::SleighService> sleigh,
                     int pointerSize, CompilerSpec& compiler)
        : id_(pointerSize == 8 ? "x86:LE:64:default" : "x86:LE:32:default"),
          processor_(&Processor::findOrPossiblyCreateProcessor("x86")), addressFactory_(&addressFactory),
          sleigh_(std::move(sleigh)), compiler_(&compiler), pointerSize_(pointerSize) {
        if (pointerSize_ != 4 && pointerSize_ != 8) throw std::invalid_argument("Unsupported x86 pointer width");
    }
    /// Return loaded language identity.
    /// @return Value-semantic source LanguageID.
    LanguageID getLanguageID() const override { return id_; }
    /// Return the canonical x86 processor object.
    /// @return Process-wide Processor identity.
    const Processor& getProcessor() const override { return *processor_; }
    /// Return PE RAM as the default code space.
    /// @return Program-owned default address namespace.
    address::AddressSpace& getDefaultSpace() const override { return addressFactory_->getDefaultAddressSpace(); }
    /// Return PE RAM as the default data space for unified x86.
    /// @return Program-owned default data namespace.
    address::AddressSpace& getDefaultDataSpace() const override { return addressFactory_->getDefaultAddressSpace(); }
    /// Return the shared source address factory.
    /// @return Program-owned namespace resolver.
    address::AddressFactory& getAddressFactory() const override { return *addressFactory_; }
    /// Windows x86 PE images are little-endian.
    /// @return False.
    bool isBigEndian() const override { return false; }
    /// x86 permits byte-aligned instruction starts.
    /// @return One byte.
    int getInstructionAlignment() const override { return 1; }
    /// No architecture symbols are synthesized independently of PE imports/exports.
    /// @return Stable empty language default-symbol list.
    const std::vector<AddressLabelInfoPtr>& getDefaultSymbols() const override {
        static const std::vector<AddressLabelInfoPtr> none;
        return none;
    }
    /// Return a source processor property or its caller fallback.
    /// @param key Property key. @param defaultBoolean Fallback when absent.
    /// @return Fallback; no non-PE language property file is implied.
    bool getPropertyAsBoolean(std::string_view key, bool defaultBoolean) const override { (void)key; return defaultBoolean; }
    /// Return a source processor integer property or its caller fallback.
    /// @param key Property key. @param defaultInt Fallback when absent.
    /// @return Fallback.
    int getPropertyAsInt(std::string_view key, int defaultInt) const override { (void)key; return defaultInt; }
    /// Query an unmodeled processor property.
    /// @param key Exact property key.
    /// @return Null because the loaded SLA service does not provide language property metadata.
    std::optional<std::string> getProperty(std::string_view key) const override { (void)key; return std::nullopt; }
    /// Return the configured Windows compiler profile.
    /// @return Program-owned specification.
    CompilerSpec& getDefaultCompilerSpec() const override { return *compiler_; }
    /// Resolve register storage by canonical name through the loaded SLA.
    /// @param name Exact/canonical source register name.
    /// @return Stable cached register or null when absent.
    RegisterPtr getRegister(std::string_view name) const override { return ensureRegister(name); }
    /// Resolve the largest register that starts at a storage address.
    /// @param addr Register-space address.
    /// @param size Exact candidate size; source interface exact-size lookup.
    /// @return Matching register or null.
    RegisterPtr getRegister(const address::AddressPtr& addr, int size) const override {
        if (!addr || size <= 0 || !sleigh_) return nullptr;
        const auto name = sleigh_->register_name(addr->getAddressSpace().getName(),
                                                 static_cast<std::uint64_t>(addr->getOffset()),
                                                 static_cast<std::uint32_t>(size));
        return name.empty() ? nullptr : ensureRegister(name);
    }
    /// Return registers materialized so far from the SLA.
    /// @return Cached identities in first-resolution order; the Sleigh API does not enumerate all registers.
    std::vector<RegisterPtr> getRegisters() const override { return registerOrder_; }
    /// Resolve x86 PC register lazily.
    /// @return RIP/EIP or null if absent from the selected SLA.
    RegisterPtr getProgramCounter() const override { return ensureRegister(pointerSize_ == 8 ? "RIP" : "EIP"); }
    /// x86 has no base context register.
    /// @return Null source value.
    RegisterPtr getContextBaseRegister() const override { return nullptr; }
};

} // namespace ghidra::program::model::lang

export namespace ghidra::program::model::listing {
/// Program-local bookmark database keyed by address, type and category.
class InMemoryBookmarkManager final : public BookmarkManager {
    /// Stable bookmark objects in source address order.
    std::map<address::AddressPtr, std::vector<BookmarkPtr>, address::AddressLess> bookmarks_;
public:
    /// Snapshot all bookmark objects in source address order; same-address entries retain insertion order.
    /// @return Cursor retaining each real object for a complete export or inspection.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/BookmarkManager.java (getBookmarksIterator)
    ghidra::util::datastruct::JavaIterator<BookmarkPtr> getBookmarksIterator() const override {
        auto values = std::make_shared<std::vector<BookmarkPtr>>();
        for (const auto& [location, bucket] : bookmarks_) {
            static_cast<void>(location);
            values->insert(values->end(), bucket.begin(), bucket.end());
        }
        auto index = std::make_shared<std::size_t>();
        return { [values, index] { return *index < values->size(); },
            [values, index] { return values->at((*index)++); } };
    }
    /// Return the exact bookmark tuple, if one is already stored.
    /// @param addr Attachment address.
    /// @param type Source type.
    /// @param category Source category.
    /// @return Stable matching identity or null.
    BookmarkPtr getBookmark(const address::AddressPtr& addr, std::string_view type, std::string_view category) const override {
        const auto found = bookmarks_.find(addr);
        if (found == bookmarks_.end()) return nullptr;
        for (const auto& bookmark : found->second)
            if (bookmark->getType() == type && bookmark->getCategory() == category) return bookmark;
        return nullptr;
    }
    /// Create or update one source-keyed bookmark.
    /// @param addr Mapped program address.
    /// @param type Bookmark type.
    /// @param category Category key.
    /// @param comment Diagnostic to retain.
    /// @return Stable inserted or updated object.
    BookmarkPtr setBookmark(const address::AddressPtr& addr, std::string_view type, std::string category,
                            std::string comment) override {
        if (!addr) throw std::invalid_argument("Bookmark address must not be null");
        if (auto found = getBookmark(addr, type, category)) { found->setComment(std::move(comment)); return found; }
        auto bookmark = std::make_shared<Bookmark>(addr, std::string(type), std::move(category), std::move(comment));
        bookmarks_[addr].push_back(bookmark);
        return bookmark;
    }
    /// Remove bookmarks intersecting an address restriction while honoring cancellation per record.
    /// @param set Inclusive address filter.
    /// @param type Exact bookmark type, or empty to remove every type.
    /// @param monitor Source cancellation/progress monitor.
    void removeBookmarks(const address::AddressSetView& set, std::string_view type,
                         ghidra::util::task::TaskMonitor& monitor) override {
        for (auto bucket = bookmarks_.begin(); bucket != bookmarks_.end();) {
            auto& values = bucket->second;
            std::erase_if(values, [&](const BookmarkPtr& bookmark) {
                if (!set.contains(bookmark->getAddress()) || bookmark->getType() != type) return false;
                monitor.increment();
                return true;
            });
            bucket = values.empty() ? bookmarks_.erase(bucket) : std::next(bucket);
        }
    }
    /// Remove bookmarks matching both source type and category in the supplied range.
    /// @param set Inclusive address filter. @param type Exact type string. @param category Exact category string.
    /// @param monitor Cancellation/progress monitor advanced once per removed object.
    void removeBookmarks(const address::AddressSetView& set, std::string_view type,
                         std::string_view category, ghidra::util::task::TaskMonitor& monitor) override {
        for (auto bucket = bookmarks_.begin(); bucket != bookmarks_.end();) {
            auto& values = bucket->second;
            std::erase_if(values, [&](const BookmarkPtr& bookmark) {
                if (!set.contains(bookmark->getAddress()) || bookmark->getType() != type ||
                    bookmark->getCategory() != category) return false;
                monitor.increment();
                return true;
            });
            bucket = values.empty() ? bookmarks_.erase(bucket) : std::next(bucket);
        }
    }
};

/// Register context database storing inclusive address-ranged values for lazily materialized registers.
class InMemoryProgramContext final : public ProgramContext {
    /// Source value row with its register identity and inclusive address scope.
    struct Entry {
        /// Register descriptor owning mask and value bits.
        lang::RegisterPtr reg;
        /// Inclusive first instruction/data address.
        address::AddressPtr start;
        /// Inclusive final instruction/data address.
        address::AddressPtr end;
        /// Source mask/value object.
        lang::RegisterValuePtr value;
    };
    /// Program language provides identity-stable register lookups.
    lang::Language* language_;
    /// Canonical non-default rows; each base-register bank has disjoint, address-ordered ranges.
    std::vector<Entry> values_;
public:
    /// Bind this context to one owning language.
    /// @param language Program-owned register language.
    explicit InMemoryProgramContext(lang::Language& language) : language_(&language) {}
    /// Resolve a language register by its exact source-visible name.
    /// @param name Register name.
    /// @return Stable lazy register identity or null.
    lang::RegisterPtr getRegister(std::string_view name) const override { return language_->getRegister(name); }
    /// Return all distinct registers that have explicit stored value rows.
    /// @return Materialized language-register identities in language resolution order.
    std::vector<lang::RegisterPtr> getRegistersWithValues() const override {
        std::vector<lang::RegisterPtr> result;
        // Language enumeration is lazy; report only already-materialized identities backed by an explicit row.
        for (const auto& reg : language_->getRegisters()) {
            const auto base = reg->getBaseRegister();
            if (std::ranges::find(result, reg) == result.end() &&
                std::ranges::any_of(values_, [&](const Entry& entry) { return entry.reg == base; }))
                result.push_back(reg);
        }
        return result;
    }
    /// Iterate canonical base-register rows that carry any explicit value bit.
    /// @param registerValue Register or subregister whose selected bits are requested.
    /// @return Address-ordered snapshot of explicit base rows; defaults are never included.
    address::AddressRangeIterator getRegisterValueAddressRanges(const lang::RegisterPtr& registerValue) const override {
        if (!registerValue) throw std::invalid_argument("Register context range query requires a register");
        auto ranges = std::make_shared<std::vector<address::AddressRangePtr>>();
        const auto base = registerValue->getBaseRegister();
        for (const auto& entry : values_) {
            if (entry.reg != base) continue;
            // Ghidra's RegisterAddressRangeIterator tests hasAnyValue on the base-sized byte array,
            // so a stored sibling bit keeps the shared base row visible for each register view.
            if (entry.value->hasAnyValue())
                ranges->push_back(std::make_shared<address::AddressRangeImpl>(entry.start, entry.end));
        }
        auto index = std::make_shared<std::size_t>();
        return { [ranges, index] { return *index < ranges->size(); },
                 [ranges, index] { return ranges->at((*index)++); } };
    }
    /// Return the language base context register, when one exists.
    /// @return Original null/sentinel for x86 languages without a base context register.
    lang::RegisterPtr getBaseContextRegister() const override { return language_->getContextBaseRegister(); }
    /// Resolve the canonical stored value for a register whose inclusive scope contains an address.
    /// @param registerValue Register identity to query.
    /// @param address Candidate instruction/data address.
    /// @return Exact stored masked value or null.
    lang::RegisterValuePtr getRegisterValue(const lang::RegisterPtr& registerValue,
                                             const address::AddressPtr& address) const override {
        if (!registerValue || !address) return nullptr;
        const auto base = registerValue->getBaseRegister();
        for (const auto& entry : values_) {
            if (entry.reg != base || entry.start->compareTo(address) > 0 || entry.end->compareTo(address) < 0) continue;
            return entry.value->getRegisterValue(registerValue);
        }
        return nullptr;
    }
    /// Apply one masked value using Ghidra's overlap merge, replacement, and adjacent-row coalescing rules.
    /// @param start Inclusive first address.
    /// @param end Inclusive last address in the same space.
    /// @param value Register value whose stable register descriptor identifies the context bank.
    void setRegisterValue(const address::AddressPtr& start, const address::AddressPtr& end,
                          const lang::RegisterValuePtr& value) override {
        // Reject cross-space/reversed intervals before any row is split or replaced.
        if (!start || !end || !value || start->compareTo(end) > 0 || !start->hasSameAddressSpace(end))
            throw std::invalid_argument("Context range and value must be valid and address-space consistent");
        const auto reg = value->getRegister()->getBaseRegister();
        const auto baseValue = value->getBaseRegisterValue();
        // Ghidra bypasses byte merging only for a fully known base-register assignment.
        const bool replaceFullyValidBase = value->getRegister()->isBaseRegister() && value->hasValue();
        std::vector<Entry> existing;
        std::vector<Entry> replacement;
        // Rebuild only this base register's range map; all other banks retain their row identities.
        for (const auto& entry : values_) {
            if (entry.reg != reg) {
                replacement.push_back(entry);
                continue;
            }
            existing.push_back(entry);
        }
        std::ranges::sort(existing, [](const Entry& left, const Entry& right) {
            return left.start->compareTo(right.start) < 0;
        });

        address::AddressPtr nextUnassigned = start;
        for (const auto& entry : existing) {
            // A separate address space or disjoint row cannot contribute bits to this assignment.
            if (!entry.start->hasSameAddressSpace(start) || entry.end->compareTo(start) < 0 ||
                entry.start->compareTo(end) > 0) {
                replacement.push_back(entry);
                continue;
            }

            const auto overlapStart = entry.start->compareTo(start) < 0 ? start : entry.start;
            const auto overlapEnd = entry.end->compareTo(end) > 0 ? end : entry.end;
            // Preserve an old prefix that falls outside the newly assigned interval.
            if (entry.start->compareTo(start) < 0)
                replacement.push_back({reg, entry.start, start->previous(), entry.value});
            // The source range map has no row in a gap, so the incoming value starts a new row there.
            if (nextUnassigned && nextUnassigned->compareTo(overlapStart) < 0)
                replacement.push_back({reg, nextUnassigned, overlapStart->previous(), baseValue});
            // Partial writes override only masked bits; fully valid base writes replace the complete row.
            const auto combined = replaceFullyValidBase ? baseValue : entry.value->combineValues(baseValue);
            replacement.push_back({reg, overlapStart, overlapEnd, combined});
            nextUnassigned = overlapEnd->equals(end) ? nullptr : overlapEnd->next();
            // Keep any old suffix beyond the assignment rather than dropping the entire intersected row.
            if (entry.end->compareTo(end) > 0)
                replacement.push_back({reg, end->next(), entry.end, entry.value});
        }
        // Fill the trailing hole after the final old range, if the assignment extends beyond it.
        if (nextUnassigned && nextUnassigned->compareTo(end) <= 0)
            replacement.push_back({reg, nextUnassigned, end, baseValue});

        std::vector<Entry> rows;
        for (const auto& entry : replacement) if (entry.reg == reg) rows.push_back(entry);
        std::ranges::sort(rows, [](const Entry& left, const Entry& right) {
            return left.start->compareTo(right.start) < 0;
        });
        std::vector<Entry> canonical;
        for (const auto& row : rows) {
            // Adjacent identical byte arrays are one source range-map record, not separate export rows.
            if (!canonical.empty() && canonical.back().end->isSuccessor(row.start) &&
                canonical.back().value->equals(row.value)) {
                canonical.back().end = row.end;
            } else {
                canonical.push_back(row);
            }
        }
        std::erase_if(replacement, [&](const Entry& entry) { return entry.reg == reg; });
        replacement.insert(replacement.end(), canonical.begin(), canonical.end());
        values_ = std::move(replacement);
    }
    /// Test whether a masked value is available at an address.
    /// @param registerValue Register identity.
    /// @param address Candidate location.
    /// @return True when an address-ranged row matches, regardless of whether every bit is known.
    bool hasValue(const lang::RegisterPtr& registerValue, const address::AddressPtr& address) const override {
        return static_cast<bool>(getRegisterValue(registerValue, address));
    }
};

} // namespace ghidra::program::model::listing

export namespace ghidra::program::model::reloc {

/// PE relocation inventory retaining Ghidra's loader-created records and source ordering.
class InMemoryRelocationTable final : public RelocationTable {
    /// Address-ordered buckets retain duplicate records in parser/loader insertion order.
    std::map<address::AddressPtr, std::vector<RelocationPtr>, address::AddressLess> entries_;
    /// Number of entries in the original PE table, including duplicate targets.
    int count_{};
    /// Whether the source image includes any base-relocation entries.
    bool relocatable_{};
public:
    /// Materialize the fields PeLoader actually adds while loading at the preferred image base.
    /// @param image PE provider retaining parser-owned relocation rows and decoded type values.
    /// @param factory Program address factory containing the ram space.
    InMemoryRelocationTable(const std::shared_ptr<const recode::services::pe_loader::PeImage>& image,
                            address::AddressFactory& factory) {
        if (!image) throw std::invalid_argument("Relocation table requires a PE image");
        auto* ram = factory.getAddressSpace("ram");
        if (!ram) throw std::logic_error("PE ram space is missing");
        for (const auto& block : image->parsed_image().relocations()) {
            for (const auto& entry : block.entries) {
                if (entry.target_va > std::uint64_t(std::numeric_limits<std::int64_t>::max()))
                    throw std::out_of_range("PE relocation target exceeds the model's signed address constructor");
                auto addr = ram->getAddress(static_cast<std::int64_t>(entry.target_va));
                // PeLoader records preferred-base relocations as SKIPPED with only the decoded type.
                // It passes null values, bytes and symbolName, so the runtime preserves those nulls.
                entries_[addr].push_back(std::make_shared<Relocation>(
                    addr, Relocation::Status::SKIPPED, static_cast<std::int32_t>(entry.type),
                    std::nullopt, std::nullopt, std::nullopt));
                ++count_;
            }
        }
        relocatable_ = count_ > 0;
    }
    /// Test exact relocation-entry membership.
    /// @param addr Candidate byte address.
    /// @return True when at least one source relocation targets it.
    bool hasRelocation(const address::AddressPtr& addr) const override { return entries_.contains(addr); }
    /// Snapshot all actual records in ascending address order, retaining duplicate-address insertion order.
    /// @return Source-compatible address-ordered relocation cursor.
    ghidra::util::datastruct::JavaIterator<RelocationPtr> getRelocations() const override {
        auto records = std::make_shared<std::vector<RelocationPtr>>();
        records->reserve(static_cast<std::size_t>(count_));
        for (const auto& [addressValue, bucket] : entries_) {
            static_cast<void>(addressValue);
            records->insert(records->end(), bucket.begin(), bucket.end());
        }
        auto index = std::make_shared<std::size_t>();
        return { [records, index] { return *index < records->size(); },
                 [records, index] { return records->at((*index)++); } };
    }
    /// Return source table entry count, not distinct target count.
    /// @return Number of PE relocation records.
    int getSize() const override { return count_; }
    /// Report whether this PE has relocation information.
    /// @return True when at least one relocation record was loaded.
    bool isRelocatable() const override { return relocatable_; }
    /// Find the first target strictly greater than the requested address.
    /// @param addr Exclusive lower bound.
    /// @return Next relocation address or null when exhausted.
    address::AddressPtr getRelocationAddressAfter(const address::AddressPtr& addr) const override {
        const auto found = entries_.upper_bound(addr);
        return found == entries_.end() ? nullptr : found->first;
    }
};

} // namespace ghidra::program::model::reloc
