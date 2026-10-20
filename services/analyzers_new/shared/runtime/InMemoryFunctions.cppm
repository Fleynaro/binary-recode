// Module purpose: provide in-memory namespace, symbol, function and manager identities for analyzer mutation paths.
// Functions own complete discontiguous body sets, while their symbol-table identities remain stable as analyzers
// rename, create, query and remove them; the manager is the single overlap-validation authority.
export module analyzers_new.runtime:InMemoryFunctions;
import std;
import analyzers_new.model;
import analyzers_new.reference_types;
import :InMemoryReference;

export namespace ghidra::program::model::symbol {

/// Minimal named namespace identity used by the Program global scope and function parents.
class InMemoryNamespace final : public Namespace {
    /// Program identity outlives this scope.
    listing::Program* program_;
    /// Scope's owning symbol; global scope has none.
    SymbolPtr symbol_;
    /// Stable display name.
    std::string name_;
    /// Manager identity with zero reserved for global scope.
    std::int64_t id_;
    /// Parent namespace; null only for global.
    NamespacePtr parent_;
    /// Namespace body; function scopes replace this through Function.
    address::AddressSet body_;
    /// External scopes represent libraries and imports.
    bool external_;
public:
    /// Construct one scope with retained owner and parent graph.
    /// @param program Owning Program. @param name Local scope text. @param id Unique ID or global zero.
    /// @param parent Parent scope or null for global. @param external External-scope discriminator.
    InMemoryNamespace(listing::Program& program, std::string name, std::int64_t id,
                      NamespacePtr parent, bool external = false)
        : program_(&program), name_(std::move(name)), id_(id), parent_(std::move(parent)), external_(external) {}
    /// Return owning symbol, null for global.
    /// @return Retained symbol identity.
    SymbolPtr getSymbol() const override { return symbol_; }
    /// Bind the namespace symbol after the manager creates both identities.
    /// @param symbol Stable NAMESPACE symbol paired with this scope.
    void setSymbol(const SymbolPtr& symbol) { symbol_ = symbol; }
    /// Function scopes override this category; ordinary scopes use the source namespace type.
    /// @return NAMESPACE.
    Type getType() const override { return Type::NAMESPACE; }
    /// Return library membership.
    /// @return Constructor external state.
    bool isExternal() const override { return external_; }
    /// Return local name.
    /// @return Stored scope text.
    std::string getName() const override { return name_; }
    /// Return optionally qualified path.
    /// @param includeNamespacePath Include ancestors. @return Joined source scope path.
    std::string getName(bool includeNamespacePath) const override {
        if (!includeNamespacePath || !parent_) return name_;
        const auto parentName = parent_->getName(true);
        return parentName.empty() ? name_ : parentName + std::string(Namespace::DELIMITER) + name_;
    }
    /// Return stable scope ID.
    /// @return Zero for global, positive manager identity otherwise.
    std::int64_t getID() const override { return id_; }
    /// Return parent scope.
    /// @return Retained parent or null for global.
    NamespacePtr getParentNamespace() const override { return parent_; }
    /// Return empty ordinary namespace body.
    /// @return Owned address set.
    const address::AddressSetView& getBody() const override { return body_; }
    /// Replace parent after rejecting a direct self-parent cycle.
    /// @param parentNamespace New scope identity.
    void setParentNamespace(const NamespacePtr& parentNamespace) override {
        if (!parentNamespace || parentNamespace.get() == this) throw std::invalid_argument("Namespace parent is invalid");
        parent_ = parentNamespace;
    }
};

/// Mutable symbol record with stable ID and object association.
class InMemorySymbol final : public Symbol {
    /// Owning Program and symbol table identity.
    listing::Program* program_;
    /// Address where this symbol is defined.
    address::AddressPtr address_;
    /// Local name; namespace qualification is computed on query.
    std::string name_;
    /// Parent namespace identity.
    NamespacePtr parent_;
    /// Exact type singleton.
    const SymbolType* type_;
    /// Retained source provenance value; caller command values can expire after dispatch.
    SourceType source_;
    /// Stable process-local ID.
    std::int64_t id_;
    /// Primary flag within the address namespace.
    bool primary_;
    /// Dynamic defaults are separate from explicit stored symbols.
    bool dynamic_{};
    /// Non-function kinds expose no object through this model slice.
    listing::FunctionPtr object_;
    /// Deletion callback ensures all indexes are updated together.
    std::function<bool(std::int64_t)> delete_;
    /// Primary callback enforces one selected symbol per address.
    std::function<void(std::int64_t, bool)> setPrimary_;
public:
    /// Construct a stable symbol value to be adopted by its table.
    /// @param program Owning Program. @param address Symbol location. @param name Local label.
    /// @param parent Scope. @param type Exact symbol-kind singleton. @param source Exact source.
    /// @param id Unique identifier. @param primary Address-primary state. @param remove Table removal callback.
    /// @param dynamic True for a computed source default symbol not persisted as an explicit label.
    InMemorySymbol(listing::Program& program, address::AddressPtr address, std::string name, NamespacePtr parent,
                   const SymbolType& type, const SourceType& source, std::int64_t id, bool primary,
                   std::function<bool(std::int64_t)> remove,
                   std::function<void(std::int64_t, bool)> setPrimary, bool dynamic = false)
        : program_(&program), address_(std::move(address)), name_(std::move(name)), parent_(std::move(parent)),
          type_(&type), source_(source), id_(id), primary_(primary), dynamic_(dynamic), delete_(std::move(remove)),
          setPrimary_(std::move(setPrimary)) {}
    /// Retain associated function after manager creation.
    /// @param function Function identity; null when a symbol is not a function.
    void bindFunction(const listing::FunctionPtr& function) { object_ = function; }
    /// Return source address.
    /// @return Stable address identity.
    address::AddressPtr getAddress() const override { return address_; }
    /// Return associated function object.
    /// @return Function for FUNCTION symbols; null otherwise.
    listing::FunctionPtr getObject() const override { return object_; }
    /// Return local or namespace-qualified name.
    /// @param includeNamespace Include parent path. @return Source display name.
    std::string getName(bool includeNamespace) const override {
        if (!includeNamespace || !parent_ || parent_->isGlobal()) return name_;
        return parent_->getName(true) + std::string(Namespace::DELIMITER) + name_;
    }
    /// Return exact provenance.
    /// @return Stored SourceType singleton.
    const SourceType& getSource() const override { return source_; }
    /// Return exact kind identity.
    /// @return Stored SymbolType singleton.
    const SymbolType& getSymbolType() const override { return *type_; }
    /// Return the owning namespace identity.
    /// @return Retained parent namespace.
    NamespacePtr getParentNamespace() const override { return parent_; }
    /// Return dynamic/default state.
    /// @return True for a computed default symbol that is generated from an address/code unit.
    bool isDynamic() const override { return dynamic_; }
    /// Return primary state.
    /// @return Stored address-primary flag.
    bool isPrimary() const override { return primary_; }
    /// Return external scope membership.
    /// @return Parent scope's external state.
    bool isExternal() const override { return parent_ && parent_->isExternal(); }
    /// Test whether the owning Program marks this label as an external entry point.
    /// @return Symbol-table entry-point membership for the symbol address.
    bool isExternalEntryPoint() const override {
        return program_->getSymbolTable().isExternalEntryPoint(address_);
    }
    /// Return unique source ID.
    /// @return Stable positive identity.
    std::int64_t getID() const override { return id_; }
    /// Rename the symbol while preserving provenance precedence.
    /// @param name New nonempty name. @param source New exact provenance.
    void setName(std::string name, const SourceType& source) override {
        if (name.empty()) throw std::invalid_argument("Symbol name must not be empty");
        name_ = std::move(name);
        source_ = source;
        dynamic_ = false;
    }
    /// Delete the record through its owning index callback.
    /// @return True when still present and removed.
    bool deleteSymbol() override { return delete_ && delete_(id_); }
    /// Promote a non-function alternate label through table-wide exclusivity.
    /// @return True only on a real primary transition; source function symbols are not manually promotable.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Symbol.java (setPrimary)
    bool setPrimary() override {
        if (primary_ || *type_ == SymbolType::FUNCTION) return false;
        if (setPrimary_) setPrimary_(id_, true);
        else primary_ = true;
        return primary_;
    }
    /// Return owning Program.
    /// @return Program retained for symbol lifetime.
    listing::Program& getProgram() const override { return *program_; }
    /// Set table primary metadata after validation.
    /// @param value New primary state.
    void setPrimaryState(bool value) { primary_ = value; }
};

/// Program-owned symbol table for global labels, function symbols, namespaces and exported entries.
class InMemorySymbolTable final : public SymbolTable {
    /// Program reference used by symbols and external-entry references.
    listing::Program* program_;
    /// Stable global scope shared by functions and top-level labels.
    std::shared_ptr<InMemoryNamespace> global_;
    /// Symbols in stable insertion order.
    mutable std::vector<SymbolPtr> symbols_;
    /// Per-address symbol buckets in insertion order; the stable global list still owns range-query ordering.
    std::map<address::AddressPtr, std::vector<SymbolPtr>, address::AddressLess> symbolsByAddress_;
    /// Named child scopes retained independently from their namespace symbols.
    std::vector<NamespacePtr> namespaces_;
    /// Exported entry-point values in address order.
    std::set<address::AddressPtr, address::AddressLess> externalEntries_;
    /// Monotonic process-local symbol/scope identity.
    std::int64_t nextID_{1};
    /// Descending IDs distinguish cached dynamic names from explicit manager records.
    mutable std::int64_t nextDynamicID_{-2};

    /// Remove one identity from the owning table and update its external entry marker.
    /// @param id Unique symbol ID.
    /// @return True when a retained symbol was erased.
    bool remove(std::int64_t id) {
        const auto found = std::ranges::find_if(symbols_, [id](const SymbolPtr& value) { return value->getID() == id; });
        if (found == symbols_.end()) return false;
        const auto address = (*found)->getAddress();
        const bool removedPrimary = (*found)->isPrimary();
        symbols_.erase(found);
        const auto bucket = symbolsByAddress_.find(address);
        if (bucket != symbolsByAddress_.end()) {
            std::erase_if(bucket->second, [id](const SymbolPtr& value) { return value->getID() == id; });
            if (bucket->second.empty()) {
                symbolsByAddress_.erase(bucket);
                return true;
            }
            if (removedPrimary) {
                for (const auto& peer : bucket->second) {
                    if (auto concrete = std::dynamic_pointer_cast<InMemorySymbol>(peer)) {
                        concrete->setPrimaryState(true);
                        break;
                    }
                }
            }
        }
        return true;
    }

    /// Enforce one primary symbol for an address when callers select an alternate label.
    /// @param id Target symbol ID. @param primary Requested state.
    void setPrimary(std::int64_t id, bool primary) {
        const auto found = std::ranges::find_if(symbols_, [id](const SymbolPtr& value) { return value->getID() == id; });
        if (found == symbols_.end()) return;
        const auto address = (*found)->getAddress();
        for (const auto& peer : getSymbols(address)) {
            if (auto concrete = std::dynamic_pointer_cast<InMemorySymbol>(peer))
                concrete->setPrimaryState(primary && concrete->getID() == id);
        }
    }

    /// Discard a computed default before an explicit label/function takes ownership of the same address.
    /// @param address Location whose dynamic symbol is being replaced.
    void removeDynamicAt(const address::AddressPtr& address) {
        const auto bucket = symbolsByAddress_.find(address);
        // Loader-created function entries usually have no prior symbol; skip the global scan for that common case.
        if (bucket == symbolsByAddress_.end() ||
            std::ranges::none_of(bucket->second, [](const SymbolPtr& candidate) { return candidate->isDynamic(); })) return;
        std::erase_if(symbols_, [&](const SymbolPtr& candidate) {
            return candidate->isDynamic() && candidate->getAddress()->equals(address);
        });
        std::erase_if(bucket->second, [](const SymbolPtr& candidate) { return candidate->isDynamic(); });
        if (bucket->second.empty()) {
            symbolsByAddress_.erase(bucket);
        } else if (std::ranges::none_of(bucket->second, [](const SymbolPtr& peer) { return peer->isPrimary(); })) {
            if (auto concrete = std::dynamic_pointer_cast<InMemorySymbol>(bucket->second.front()))
                concrete->setPrimaryState(true);
        }
    }

    /// Allocate a source symbol and retain it in the address symbol list.
    /// @param address Definition address. @param name Symbol text. @param parent Scope.
    /// @param type Exact symbol kind. @param source Provenance. @param dynamic True for a computed default.
    /// @return Retained symbol.
    SymbolPtr insert(const address::AddressPtr& address, std::string name, const NamespacePtr& parent,
                     const SymbolType& type, const SourceType& source, bool dynamic = false) {
        if (!dynamic) removeDynamicAt(address);
        const auto peers = getSymbols(address);
        const bool primary = std::ranges::none_of(peers, [](const SymbolPtr& peer) { return peer->isPrimary(); });
        const auto id = dynamic ? nextDynamicID_-- : nextID_++;
        auto symbol = std::make_shared<InMemorySymbol>(*program_, address, std::move(name), parent, type, source,
            id, primary, [this](std::int64_t symbolID) { return remove(symbolID); },
            [this](std::int64_t symbolID, bool value) { setPrimary(symbolID, value); }, dynamic);
        symbols_.push_back(symbol);
        // Keep this address-local view in the same insertion order used by the source SymbolTable API.
        symbolsByAddress_[address].push_back(symbol);
        return symbol;
    }

    /// Build a source dynamic data label only when a referenced defined code unit has a default prefix.
    /// @param address Referenced memory address; offcuts use the containing data unit's source start.
    /// @return Cached dynamic label or null for non-data/unlabelable addresses.
    SymbolPtr createDynamicDataSymbol(const address::AddressPtr& address) const {
        if (!address || !address->isMemoryAddress()) return nullptr;
        const auto data = program_->getListing().getDefinedDataContaining(address);
        if (!data || !data->getDataType()) return nullptr;
        const auto dataType = data->getDataType();
        const auto prefix = dataType->getDefaultLabelPrefix();
        if (!prefix || prefix->empty()) return nullptr;

        std::string label = *prefix;
        if (*prefix == "s") {
            try {
                const auto value = data->getValue();
                if (const auto* text = std::get_if<std::string>(&value)) {
                    std::string display;
                    display.reserve(std::min<std::size_t>(text->size(), 32U));
                    bool replaceNext = false;
                    for (const unsigned char character : *text) {
                        if (display.size() >= 32U) break;
                        if (character == ' ' || character < 0x20U || character > 0x7eU) {
                            replaceNext = !display.empty();
                            continue;
                        }
                        if (replaceNext) display.push_back('_');
                        display.push_back(static_cast<char>(character));
                        replaceNext = false;
                    }
                    if (!display.empty()) label += "_" + display;
                }
            } catch (const std::exception&) {
                // A malformed/unsupported string value falls back to its stable type prefix, as source symbols do.
            }
        } else if (*prefix == "PTR") {
            try {
                const auto value = data->getValue();
                if (const auto* target = std::get_if<address::AddressPtr>(&value); target && *target) {
                    if (const auto targetSymbol = program_->getSymbolTable().getPrimarySymbol(*target))
                        label += "_" + targetSymbol->getName(false);
                }
            } catch (const std::exception&) {
                // Unresolved pointer values retain only the generic PTR prefix.
            }
        }
        label += "_" + std::format("{:x}", std::bit_cast<std::uint64_t>(data->getMinAddress()->getOffset()));
        auto* mutableTable = const_cast<InMemorySymbolTable*>(this);
        return mutableTable->insert(data->getMinAddress(), std::move(label), mutableTable->global_,
                                    SymbolType::LABEL, SourceType::DEFAULT, true);
    }

public:
    /// Construct the global namespace identity for one Program.
    /// @param program Program retained by every created symbol.
    explicit InMemorySymbolTable(listing::Program& program)
        : program_(&program), global_(std::make_shared<InMemoryNamespace>(program, "", 0, nullptr)) {}
    /// Return symbols selected by address set and exact type identity.
    /// @param set Address restriction. @param type Exact source type. @param includeDynamicSymbols Include computed labels.
    /// @return Stable snapshot cursor.
    SymbolIterator getSymbols(const address::AddressSetView& set, const SymbolType& type,
                              bool includeDynamicSymbols) const override {
        std::vector<SymbolPtr> result;
        for (const auto& value : symbols_)
            if (set.contains(value->getAddress()) && &value->getSymbolType() == &type &&
                (includeDynamicSymbols || !value->isDynamic())) result.push_back(value);
        std::ranges::stable_sort(result, [](const auto& left, const auto& right) {
            const auto order = left->getAddress()->compareTo(right->getAddress());
            return order != 0 ? order < 0 : left->getID() < right->getID();
        });
        auto cursor = std::make_shared<std::size_t>(); auto retained = std::make_shared<std::vector<SymbolPtr>>(std::move(result));
        return SymbolIterator([cursor, retained] { return *cursor < retained->size(); }, [cursor, retained] { return (*retained)[(*cursor)++]; });
    }
    /// Return explicit or already materialized dynamic symbols at one address in insertion order.
    /// @param address Candidate address. @return Stable value snapshot.
    std::vector<SymbolPtr> getSymbols(const address::AddressPtr& address) const override {
        if (!address) return {};
        const auto bucket = symbolsByAddress_.find(address);
        return bucket == symbolsByAddress_.end() ? std::vector<SymbolPtr>{} : bucket->second;
    }
    /// Return an explicit primary symbol or lazily materialize a source default label for referenced data.
    /// @param address Candidate location. @return Primary identity or null.
    SymbolPtr getPrimarySymbol(const address::AddressPtr& address) const override {
        for (const auto& symbol : getSymbols(address)) if (symbol->isPrimary()) return symbol;
        return createDynamicDataSymbol(address);
    }
    /// Resolve a retained reference association before falling back to a destination's primary symbol.
    /// @param reference Source reference; null returns null.
    /// @return Existing associated symbol or primary target symbol.
    SymbolPtr getSymbol(const ReferencePtr& reference) const override {
        if (!reference) return nullptr;
        if (reference->isMemoryReference() && reference->getSymbolID() >= 0) {
            const auto found = std::ranges::find_if(symbols_, [&](const SymbolPtr& candidate) {
                return candidate->getID() == reference->getSymbolID();
            });
            if (found != symbols_.end() && (*found)->getAddress()->equals(reference->getToAddress())) return *found;
        }
        return getPrimarySymbol(reference->getToAddress());
    }
    /// Find a global-scope name at one address.
    /// @param name Local name. @param address Definition address.
    /// @return Matching top-level symbol or null.
    SymbolPtr getGlobalSymbol(std::string_view name, const address::AddressPtr& address) const override {
        for (const auto& symbol : getSymbols(address))
            if (symbol->getName(false) == name && symbol->getSymbolType().getID() != SymbolType::NAMESPACE.getID())
                return symbol;
        return nullptr;
    }
    /// Iterate exported PE entry points.
    /// @return Address-ordered cursor snapshot.
    address::AddressIterator getExternalEntryPointIterator() const override {
        auto retained = std::make_shared<std::vector<address::AddressPtr>>(externalEntries_.begin(), externalEntries_.end());
        auto cursor = std::make_shared<std::size_t>();
        return address::AddressIterator([cursor, retained] { return *cursor < retained->size(); },
            [cursor, retained]() -> address::AddressPtr { return *cursor < retained->size() ? (*retained)[(*cursor)++] : nullptr; });
    }
    /// Test exported-entry metadata.
    /// @param addr Candidate location. @return True when explicitly added as an entry.
    bool isExternalEntryPoint(const address::AddressPtr& addr) const override { return externalEntries_.contains(addr); }
    /// Add an exported entry and its source EXTERNAL_REF sentinel record.
    /// @param addr Loaded PE target entry.
    void addExternalEntryPoint(const address::AddressPtr& addr) override {
        if (!addr || !addr->isMemoryAddress()) throw std::invalid_argument("External entry point must be a loaded-memory address");
        if (!externalEntries_.insert(addr).second) return;
        program_->getReferenceManager().addReference(std::make_shared<InMemoryReference>(address::Address::NO_ADDRESS, addr,
            RefType::EXTERNAL_REF, SourceType::ANALYSIS, listing::CodeUnit::MNEMONIC, true));
    }
    /// Remove external-entry state and its manager sentinel reference.
    /// @param addr Existing target address.
    void removeExternalEntryPoint(const address::AddressPtr& addr) override {
        externalEntries_.erase(addr);
        if (auto reference = program_->getReferenceManager().getReference(address::Address::NO_ADDRESS, addr, listing::CodeUnit::MNEMONIC))
            program_->getReferenceManager().deleteReference(reference);
    }
    /// Create/reuse a global label by exact name and address.
    /// @param addr Definition address. @param name Local label. @param source Provenance.
    /// @return Stable label identity.
    SymbolPtr createLabel(const address::AddressPtr& addr, std::string name, const SourceType& source) override {
        return createLabel(addr, std::move(name), global_, source);
    }
    /// Create/reuse a label in a parent namespace.
    /// @param addr Definition address. @param name Local label. @param namespaceValue Parent. @param source Provenance.
    /// @return Stable label identity.
    SymbolPtr createLabel(const address::AddressPtr& addr, std::string name, const NamespacePtr& namespaceValue,
                           const SourceType& source) override {
        if (!addr || name.empty()) throw std::invalid_argument("Label requires address and name");
        const auto parent = namespaceValue ? namespaceValue : std::static_pointer_cast<Namespace>(global_);
        for (const auto& symbol : getSymbols(addr))
            if (symbol->getName(false) == name && symbol->getParentNamespace() == parent) return symbol;
        // Source SymbolManager.tryUpdatingDefaultFunction promotes an imported label onto a default function
        // when its requested namespace is global or the function's own parent; it does not add a duplicate label.
        const auto primary = getPrimarySymbol(addr);
        if (addr->isMemoryAddress() && primary && primary->getSymbolType() == SymbolType::FUNCTION &&
            primary->getSource() == SourceType::DEFAULT &&
            (parent->isGlobal() || primary->getParentNamespace() == parent)) {
            primary->setName(std::move(name), source);
            return primary;
        }
        return insert(addr, std::move(name), parent, SymbolType::LABEL, source);
    }
    /// Create/reuse a named child scope.
    /// @param parent Parent scope, null for global. @param name Scope text. @param source Provenance.
    /// @return Retained namespace object.
    NamespacePtr createNameSpace(const NamespacePtr& parent, std::string name, const SourceType& source) override {
        if (name.empty()) throw std::invalid_argument("Namespace name must not be empty");
        const auto parentScope = parent ? parent : std::static_pointer_cast<Namespace>(global_);
        for (const auto& existing : namespaces_)
            if (existing->getName() == name && existing->getParentNamespace() == parentScope) return existing;
        auto space = std::make_shared<InMemoryNamespace>(*program_, name, nextID_++, parentScope);
        auto symbol = insert(address::Address::NO_ADDRESS, std::move(name), parentScope, SymbolType::NAMESPACE, source);
        space->setSymbol(symbol);
        namespaces_.push_back(space);
        return space;
    }
    /// Create or reuse an external-library scope for PE import symbols.
    /// @param name Exact DLL name retained in the import descriptor.
    /// @return Stable external namespace identity.
    NamespacePtr createExternalNamespace(std::string name) {
        if (name.empty()) throw std::invalid_argument("External namespace name must not be empty");
        for (const auto& existing : namespaces_)
            if (existing->isExternal() && existing->getName() == name) return existing;
        auto space = std::make_shared<InMemoryNamespace>(*program_, name, nextID_++, global_, true);
        auto symbol = insert(address::Address::NO_ADDRESS, name, global_, SymbolType::NAMESPACE, SourceType::ANALYSIS);
        space->setSymbol(symbol);
        namespaces_.push_back(space);
        return space;
    }
    /// Create a FUNCTION symbol as part of the FunctionManager's single transaction.
    /// @param address Function entry. @param name Generated or explicit name. @param source Name provenance.
    /// @return Unbound symbol; manager binds the created function immediately.
    SymbolPtr createFunctionSymbol(const address::AddressPtr& address, std::string name, const SourceType& source) {
        auto parent = std::static_pointer_cast<Namespace>(global_);
        auto provenance = source;
        const auto primary = getPrimarySymbol(address);
        SymbolPtr matching;
        for (const auto& existing : getSymbols(address)) {
            if (existing->getName(false) == name && existing->getParentNamespace() == parent) {
                matching = existing;
                break;
            }
        }
        // Match SymbolManager.findSymbolToPromote and cleanUpSymbols: default function names inherit the
        // primary label, while explicitly named functions only consume an exact-name or dynamic match.
        const auto promoted = source == SourceType::DEFAULT ? primary :
            primary && primary->isDynamic() ? primary : matching;
        if (promoted) {
            if (!promoted->isDynamic()) {
                name = promoted->getName(false);
                parent = promoted->getParentNamespace();
                provenance = promoted->getSource();
            }
            promoted->deleteSymbol();
        }
        for (const auto& existing : getSymbols(address))
            if (auto concrete = std::dynamic_pointer_cast<InMemorySymbol>(existing)) concrete->setPrimaryState(false);
        auto function = insert(address, std::move(name), parent, SymbolType::FUNCTION, provenance);
        // Function insertion owns its primary state; public Symbol.setPrimary is intentionally labels-only.
        if (auto concrete = std::dynamic_pointer_cast<InMemorySymbol>(function)) concrete->setPrimaryState(true);
        return function;
    }
    /// Return Program global namespace.
    /// @return Stable zero-ID namespace object.
    NamespacePtr getGlobalNamespace() const { return global_; }
};

} // namespace ghidra::program::model::symbol

export namespace ghidra::program::model::listing {

/// In-memory function retaining body, symbol, thunk and analyzer-facing flags.
class InMemoryFunction final : public Function {
    /// Program lifetime owner.
    Program* program_;
    /// Manager validates replacement ranges and commits their index before the no-throw body move.
    std::function<void(const Function*, const address::AddressSetView&)> updateBodyIndex_;
    /// Manager-owned reverse lookup scans the source thunk relation at query time.
    std::function<std::vector<address::AddressPtr>(const Function&, bool)> thunkAddresses_;
    /// Entry and complete discontiguous body.
    address::AddressPtr entry_;
    address::AddressSet body_;
    /// Stable paired FUNCTION symbol.
    symbol::SymbolPtr symbol_;
    /// Global namespace parent for PE functions.
    symbol::NamespacePtr parent_;
    /// Function-local flags.
    bool noReturn_{};
    /// ExternalLocation-backed functions live outside mapped memory and retain an empty body.
    bool external_{};
    /// Optional target whose cycle must be rejected.
    FunctionPtr thunk_;
    /// Registered Sleigh/compiler callfixup text.
    std::optional<std::string> callFixup_;
public:
    /// Construct a function after entry/body checks have been performed by its manager.
    /// @param program Program owner. @param entry Entry identity. @param body Complete body.
    /// @param symbol Paired FUNCTION symbol. @param parent Owning global/function/external namespace.
    /// @param updateBodyIndex Manager validation and interval-index callback.
    /// @param external True for an ExternalLocation function with no mapped body.
    InMemoryFunction(Program& program, address::AddressPtr entry, const address::AddressSetView& body,
                      symbol::SymbolPtr symbol, symbol::NamespacePtr parent,
                      std::function<void(const Function*, const address::AddressSetView&)> updateBodyIndex,
                      std::function<std::vector<address::AddressPtr>(const Function&, bool)> thunkAddresses,
                      bool external = false)
        : program_(&program), updateBodyIndex_(std::move(updateBodyIndex)), thunkAddresses_(std::move(thunkAddresses)), entry_(std::move(entry)), body_(body),
          symbol_(std::move(symbol)), parent_(std::move(parent)), external_(external) {}
    /// Return entry.
    /// @return Stable entry address.
    address::AddressPtr getEntryPoint() const override { return entry_; }
    /// Return complete body view.
    /// @return Function-owned discontiguous address set.
    const address::AddressSetView& getBody() const override { return body_; }
    /// Return non-null body view.
    /// @return Address of retained body set.
    const address::AddressSetView* getBodyOrNull() const override { return &body_; }
    /// Replace body after entry and manager-overlap checks.
    /// @param body New complete address inventory.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java (setBody)
    void setBody(const address::AddressSetView& body) override {
        if (external_) throw std::logic_error("External functions do not own mapped memory bodies");
        if (body.isEmpty() || !body.contains(entry_)) throw std::invalid_argument("Function body must contain its entry");
        address::AddressSet replacement(body);
        if (updateBodyIndex_) updateBodyIndex_(this, replacement);
        body_ = std::move(replacement);
    }
    /// Return paired symbol.
    /// @return Stable FUNCTION symbol.
    symbol::SymbolPtr getSymbol() const override { return symbol_; }
    /// Return local function symbol name.
    /// @return Current symbol label.
    std::string getName() const override { return symbol_->getName(false); }
    /// Report thunk state.
    /// @return True when a target is assigned.
    bool isThunk() const override { return static_cast<bool>(thunk_); }
    /// Return target with cycle-safe optional recursive traversal.
    /// @param recursive Follow source thunk chain. @return Resolved target or null.
    FunctionPtr getThunkedFunction(bool recursive) const override {
        auto target = thunk_;
        if (recursive) {
            std::unordered_set<const Function*> seen{this};
            while (target && target->isThunk()) {
                if (!seen.insert(target.get()).second) throw std::logic_error("Thunk cycle in Program function graph");
                target = target->getThunkedFunction(false);
            }
        }
        return target;
    }
    /// Assign or clear target after rejecting a cycle.
    /// @param thunkedFunction Target function or null.
    void setThunkedFunction(const FunctionPtr& thunkedFunction) override {
        if (thunkedFunction.get() == this) throw std::invalid_argument("Function cannot thunk to itself");
        auto candidate = thunkedFunction;
        std::unordered_set<const Function*> seen{this};
        while (candidate) {
            if (!seen.insert(candidate.get()).second) throw std::invalid_argument("Thunk assignment would create a cycle");
            candidate = candidate->getThunkedFunction(false);
        }
        thunk_ = thunkedFunction;
    }
    /// Return source thunkers; reverse relationships are not separately indexed.
    /// @param recursive Include recursive descendants. @return Null when no reverse index is populated.
    std::optional<std::vector<address::AddressPtr>> getFunctionThunkAddresses(bool recursive) const override {
        if (!thunkAddresses_) return std::nullopt;
        auto result = thunkAddresses_(*this, recursive);
        return result.empty() ? std::nullopt : std::optional<std::vector<address::AddressPtr>>(std::move(result));
    }
    /// Return no-return attribute.
    /// @return Stored function state.
    bool hasNoReturn() const override { return noReturn_; }
    /// Change no-return attribute.
    /// @param hasNoReturn New state.
    void setNoReturn(bool hasNoReturn) override { noReturn_ = hasNoReturn; }
    /// Return optional call-fixup text.
    /// @return Registered name or null.
    std::optional<std::string> getCallFixup() const override { return callFixup_; }
    /// Set a call-fixup only when present in the language compiler profile.
    /// @param name Exact source name.
    void setCallFixup(std::string name) override {
        const auto names = program_->getCompilerSpec().getPcodeInjectLibrary().getCallFixupNames();
        if (std::ranges::find(names, name) == names.end()) throw std::invalid_argument("Unregistered call-fixup: " + name);
        callFixup_ = std::move(name);
    }
    /// Return whether this function is backed by an ExternalLocation rather than mapped bytes.
    /// @return Stored external-function state.
    bool isExternal() const override { return external_; }
    /// Return owning Program.
    /// @return Program retaining this function.
    Program& getProgram() const override { return *program_; }
    /// Function acts as its local namespace.
    /// @return Paired symbol.
    /// Return FUNCTION namespace category.
    /// @return Function scope type.
    symbol::Namespace::Type getType() const override { return symbol::Namespace::Type::FUNCTION; }
    /// Return inherited external/local name.
    /// @return Function symbol text.
    std::string getName(bool includeNamespacePath) const override {
        return includeNamespacePath && !parent_->isGlobal()
            ? parent_->getName(true) + std::string(symbol::Namespace::DELIMITER) + getName() : getName();
    }
    /// Return manager identity from the function symbol.
    /// @return Stable function symbol ID.
    std::int64_t getID() const override { return symbol_->getID(); }
    /// Return global parent scope.
    /// @return Stable Program namespace.
    symbol::NamespacePtr getParentNamespace() const override { return parent_; }
    /// Rename parent scope; PE function scope remains global-only.
    /// @param parentNamespace Requested parent.
    void setParentNamespace(const symbol::NamespacePtr& parentNamespace) override {
        if (parentNamespace != parent_) throw std::logic_error("PE function namespace cannot be reparented");
    }
};

/// Address-ordered function registry enforcing one owner per body byte.
class InMemoryFunctionManager final : public FunctionManager {
    /// Program owns functions and all paired symbols.
    Program* program_;
    /// Global namespace and function symbol table pair.
    symbol::InMemorySymbolTable* symbols_;
    /// Stable function identities keyed by entry address.
    std::map<address::AddressPtr, FunctionPtr, address::AddressLess> functions_;
    /// ExternalLocation-backed functions kept separate from mapped function iteration.
    std::map<address::AddressPtr, FunctionPtr, address::AddressLess> externalFunctions_;
    /// Disjoint inclusive body intervals keyed by their start; each value retains its end and owner.
    /// This ordered index makes containing lookup and candidate-range queries independent of total function count.
    std::map<address::AddressPtr, std::pair<address::AddressPtr, FunctionPtr>, address::AddressLess> bodyRanges_;
    /// Mutation revision lets the Program event collector avoid rebuilding unchanged function snapshots.
    std::uint64_t mutationVersion_ = 0;

    /// Stage index nodes for each normalized body interval without mutating the live index.
    /// @param function Owner retained by every staged interval. @param body Complete body to index.
    /// @return Ordered nodes ready to merge after overlap validation succeeds.
    std::map<address::AddressPtr, std::pair<address::AddressPtr, FunctionPtr>, address::AddressLess>
    makeBodyRangeEntries(const FunctionPtr& function, const address::AddressSetView& body) const {
        std::map<address::AddressPtr, std::pair<address::AddressPtr, FunctionPtr>, address::AddressLess> entries;
        auto ranges = body.getAddressRanges();
        while (ranges.hasNext()) {
            const auto range = ranges.next();
            entries.emplace(range->getMinAddress(), std::pair{range->getMaxAddress(), function});
        }
        return entries;
    }

    /// Erase all live index nodes represented by one body's normalized intervals.
    /// @param body Existing body whose intervals are being replaced or removed.
    void eraseBodyRangeEntries(const address::AddressSetView& body) {
        auto ranges = body.getAddressRanges();
        while (ranges.hasNext()) bodyRanges_.erase(ranges.next()->getMinAddress());
    }

    /// Validate and commit one body's index replacement only after peer overlap checks pass.
    /// @param current Function identity being changed. @param body Complete replacement body.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/function/FunctionManagerDB.java
    void replaceBody(const Function* current, const address::AddressSetView& body) {
        if (current->getBody().hasSameAddresses(body)) return;
        validate(current, body);
        const auto existing = functions_.find(current->getEntryPoint());
        if (existing == functions_.end() || existing->second.get() != current)
            throw std::logic_error("Cannot update the body of an unregistered function");

        auto replacementEntries = makeBodyRangeEntries(existing->second, body);
        eraseBodyRangeEntries(current->getBody());
        // The staged nodes avoid allocating after old intervals have been removed.
        bodyRanges_.merge(replacementEntries);
        ++mutationVersion_;
    }

    /// Validate body overlap without treating the function being modified as a peer.
    /// @param current Replaced identity or null for creation. @param body Candidate complete body.
    /// Original contract: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java
    void validate(const Function* current, const address::AddressSetView& body) const {
        auto ranges = body.getAddressRanges();
        while (ranges.hasNext()) {
            const auto candidate = ranges.next();
            const auto& start = candidate->getMinAddress();
            const auto& end = candidate->getMaxAddress();
            auto indexed = bodyRanges_.lower_bound(start);
            if (indexed != bodyRanges_.begin()) {
                const auto previous = std::prev(indexed);
                if (previous->second.first->compareTo(start) >= 0) indexed = previous;
            }
            for (; indexed != bodyRanges_.end() && indexed->first->compareTo(end) <= 0; ++indexed) {
                if (indexed->second.second.get() != current && indexed->second.first->compareTo(start) >= 0)
                    throw std::invalid_argument("Function body overlaps an existing function");
            }
        }
    }
public:
    /// Bind manager to Program and symbol table.
    /// @param program Owning Program. @param symbols Paired symbol manager.
    InMemoryFunctionManager(Program& program, symbol::InMemorySymbolTable& symbols) : program_(&program), symbols_(&symbols) {}
    /// Find exact function entry.
    /// @param entryPoint Candidate. @return Existing function or null.
    FunctionPtr getFunctionAt(const address::AddressPtr& entryPoint) const override {
        const auto found = functions_.find(entryPoint);
        if (found != functions_.end()) return found->second;
        const auto external = externalFunctions_.find(entryPoint);
        return external == externalFunctions_.end() ? nullptr : external->second;
    }
    /// Find function body owner.
    /// @param addr Candidate address. @return Containing function or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java (getFunctionContaining)
    FunctionPtr getFunctionContaining(const address::AddressPtr& addr) const override {
        if (!addr) return nullptr;
        if (addr->isExternalAddress()) return getFunctionAt(addr);
        auto indexed = bodyRanges_.upper_bound(addr);
        if (indexed == bodyRanges_.begin()) return nullptr;
        --indexed;
        return addr->compareTo(indexed->second.first) <= 0 ? indexed->second.second : nullptr;
    }
    /// Resolve a direct reference target's function object.
    /// @param address Referenced location. @return Function at target or null.
    FunctionPtr getReferencedFunction(const address::AddressPtr& address) const override {
        if (auto function = getFunctionAt(address)) return function;
        const auto symbolValue = symbols_->getPrimarySymbol(address);
        return symbolValue && symbolValue->getSymbolType().getID() == symbol::SymbolType::FUNCTION.getID()
            ? symbolValue->getObject() : nullptr;
    }
    /// Snapshot function entries intersecting an address-set restriction.
    /// @param set Entry filter. @param forward Direction.
    /// @return Entry-ordered cursor.
    FunctionIterator getFunctions(const address::AddressSetView& set, bool forward) const override {
        std::vector<FunctionPtr> values;
        for (const auto& [entry, function] : functions_) if (set.contains(entry)) values.push_back(function);
        if (!forward) std::ranges::reverse(values);
        auto cursor = std::make_shared<std::size_t>(); auto retained = std::make_shared<std::vector<FunctionPtr>>(std::move(values));
        return FunctionIterator([cursor, retained] { return *cursor < retained->size(); }, [cursor, retained] { return (*retained)[(*cursor)++]; });
    }
    /// Snapshot all mapped functions.
    /// @param forward Direction.
    /// @return Entry-ordered cursor over mapped functions; external entities use getExternalFunctions().
    FunctionIterator getFunctions(bool forward) const override {
        // The ordered registry already provides exact entry order; constructing an AddressSet of
        // every entry adds quadratic range insertion without changing this all-functions query.
        auto retained = std::make_shared<std::vector<FunctionPtr>>();
        retained->reserve(functions_.size());
        for (const auto& [entry, function] : functions_) { static_cast<void>(entry); retained->push_back(function); }
        if (!forward) std::ranges::reverse(*retained);
        auto cursor = std::make_shared<std::size_t>();
        return FunctionIterator([cursor, retained] { return *cursor < retained->size(); },
            [cursor, retained] { return (*retained)[(*cursor)++]; });
    }
    /// Snapshot ExternalLocation-backed functions in the source external iterator's address order.
    /// @return Cursor over external functions; the addresses remain in their owning EXTERNAL namespaces.
    FunctionIterator getExternalFunctions() const override {
        auto retained = std::make_shared<std::vector<FunctionPtr>>();
        retained->reserve(externalFunctions_.size());
        for (const auto& [entry, function] : externalFunctions_) {
            static_cast<void>(entry);
            retained->push_back(function);
        }
        auto cursor = std::make_shared<std::size_t>();
        return FunctionIterator([cursor, retained] { return *cursor < retained->size(); },
            [cursor, retained] { return (*retained)[(*cursor)++]; });
    }
    /// Snapshot body-overlapping functions.
    /// @param set Candidate body set.
    /// @return Entry-ordered cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/FunctionManager.java (getFunctionsOverlapping)
    FunctionIterator getFunctionsOverlapping(const address::AddressSetView& set) const override {
        std::vector<FunctionPtr> values;
        std::unordered_set<const Function*> seen;
        auto ranges = set.getAddressRanges();
        while (ranges.hasNext()) {
            const auto candidate = ranges.next();
            const auto& start = candidate->getMinAddress();
            const auto& end = candidate->getMaxAddress();
            auto indexed = bodyRanges_.lower_bound(start);
            if (indexed != bodyRanges_.begin()) {
                const auto previous = std::prev(indexed);
                if (previous->second.first->compareTo(start) >= 0) indexed = previous;
            }
            for (; indexed != bodyRanges_.end() && indexed->first->compareTo(end) <= 0; ++indexed) {
                if (indexed->second.first->compareTo(start) < 0) continue;
                const auto& function = indexed->second.second;
                if (seen.insert(function.get()).second) values.push_back(function);
            }
        }
        // The range index visits by body start, while the manager contract snapshots by entry.
        std::ranges::sort(values, [](const FunctionPtr& left, const FunctionPtr& right) {
            return left->getEntryPoint()->compareTo(*right->getEntryPoint()) < 0;
        });
        auto cursor = std::make_shared<std::size_t>(); auto retained = std::make_shared<std::vector<FunctionPtr>>(std::move(values));
        return FunctionIterator([cursor, retained] { return *cursor < retained->size(); }, [cursor, retained] { return (*retained)[(*cursor)++]; });
    }
    /// Create function and paired symbol after entry/body/overlap validation.
    /// @param name Explicit label or generated source default. @param entryPoint Function entry.
    /// @param body Complete body. @param source Symbol provenance.
    /// @return Stable function identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/function/FunctionManagerDB.java (createFunction)
    FunctionPtr createFunction(std::optional<std::string> name, const address::AddressPtr& entryPoint,
                               const address::AddressSetView& body, const symbol::SourceType& source) override {
        if (entryPoint && entryPoint->isExternalAddress())
            return createExternalFunction(entryPoint, symbols_->getPrimarySymbol(entryPoint));
        if (!entryPoint || body.isEmpty() || !body.contains(entryPoint)) throw std::invalid_argument("Function body must contain its entry point");
        if (getFunctionAt(entryPoint)) throw std::invalid_argument("A function already exists at this entry point");
        validate(nullptr, body);
        const bool defaultName = !name || name->empty() || std::ranges::all_of(*name, [](unsigned char c) {
            return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v';
        });
        const auto label = defaultName ? "FUN_" + std::format("{:x}", static_cast<std::uint64_t>(entryPoint->getUnsignedOffset())) : *name;
        // A null/blank loader function name is DEFAULT provenance, even though markAsFunction passes IMPORTED.
        auto functionSymbol = symbols_->createFunctionSymbol(entryPoint, label,
            defaultName ? symbol::SourceType::DEFAULT : source);
        auto updateBodyIndex = [this](const Function* current, const address::AddressSetView& replacement) {
            replaceBody(current, replacement);
        };
        auto thunkAddresses = [this](const Function& target, bool recursive) {
            std::vector<address::AddressPtr> result;
            std::unordered_set<const Function*> visited{&target};
            std::vector<const Function*> frontier{&target};
            while (!frontier.empty()) {
                const auto* current = frontier.back();
                frontier.pop_back();
                for (const auto& [candidateEntry, candidate] : functions_) {
                    if (candidate->getThunkedFunction(false).get() != current) continue;
                    result.push_back(candidateEntry);
                    if (recursive && visited.insert(candidate.get()).second) frontier.push_back(candidate.get());
                }
            }
            return result;
        };
        auto function = std::make_shared<InMemoryFunction>(*program_, entryPoint, body, functionSymbol,
                                                           functionSymbol->getParentNamespace(), updateBodyIndex, thunkAddresses);
        auto stagedBodyRanges = makeBodyRangeEntries(function, body);
        auto concreteSymbol = std::dynamic_pointer_cast<symbol::InMemorySymbol>(functionSymbol);
        if (!concreteSymbol) throw std::logic_error("In-memory symbol table returned a foreign symbol");
        concreteSymbol->bindFunction(function);
        functions_.emplace(entryPoint, function);
        bodyRanges_.merge(stagedBodyRanges);
        ++mutationVersion_;
        return function;
    }
    /// Materialize ExternalLocation.createFunction for a call target retained in an EXTERNAL namespace.
    /// @param entryPoint External address paired with the import symbol.
    /// @param externalSymbol Existing imported label whose name/source/parent define the function.
    /// @return Existing or newly created external function identity.
    FunctionPtr createExternalFunction(const address::AddressPtr& entryPoint,
                                       const symbol::SymbolPtr& externalSymbol) override {
        if (!entryPoint || !entryPoint->isExternalAddress() || !externalSymbol || !externalSymbol->isExternal() ||
            !externalSymbol->getAddress()->equals(entryPoint)) {
            throw std::invalid_argument("External function requires a matching external import symbol");
        }
        if (const auto existing = externalFunctions_.find(entryPoint); existing != externalFunctions_.end())
            return existing->second;

        const auto parent = externalSymbol->getParentNamespace();
        auto bodyIndex = [](const Function*, const address::AddressSetView&) {};
        auto thunkAddresses = [this](const Function& target, bool recursive) {
            std::vector<address::AddressPtr> result;
            std::unordered_set<const Function*> visited{&target};
            std::vector<const Function*> frontier{&target};
            while (!frontier.empty()) {
                const auto* current = frontier.back();
                frontier.pop_back();
                const auto collect = [&](const auto& candidates) {
                    for (const auto& [candidateEntry, candidate] : candidates) {
                        if (candidate->getThunkedFunction(false).get() != current) continue;
                        result.push_back(candidateEntry);
                        if (recursive && visited.insert(candidate.get()).second) frontier.push_back(candidate.get());
                    }
                };
                collect(functions_);
                collect(externalFunctions_);
            }
            return result;
        };
        const address::AddressSet emptyBody;
        auto function = std::make_shared<InMemoryFunction>(*program_, entryPoint, emptyBody, externalSymbol, parent,
                                                           std::move(bodyIndex), std::move(thunkAddresses), true);
        const auto concreteSymbol = std::dynamic_pointer_cast<symbol::InMemorySymbol>(externalSymbol);
        if (!concreteSymbol) throw std::logic_error("External manager returned a foreign symbol");
        concreteSymbol->bindFunction(function);
        externalFunctions_.emplace(entryPoint, function);
        ++mutationVersion_;
        return function;
    }
    /// Remove a function entry and its paired symbol.
    /// @param entryPoint Existing function entry.
    /// @return True when removed.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/function/FunctionManagerDB.java (removeFunction)
    bool removeFunction(const address::AddressPtr& entryPoint) override {
        const auto found = functions_.find(entryPoint);
        if (found == functions_.end()) return false;
        found->second->getSymbol()->deleteSymbol();
        eraseBodyRangeEntries(found->second->getBody());
        functions_.erase(found);
        ++mutationVersion_;
        return true;
    }
    /// Return current function record count.
    /// @return Number of functions.
    int getFunctionCount() const override {
        return static_cast<int>(functions_.size() + externalFunctions_.size());
    }
    /// Read successful create/body-change/removal revision for source event collection.
    /// @return Monotonic revision; unchanged/idempotent updates do not advance it.
    std::uint64_t getMutationVersion() const { return mutationVersion_; }
};

} // namespace ghidra::program::model::listing
