/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve the source Program aggregate and explicit domain-event flush boundaries.
// Abstract source contracts remain explicit until concrete native state semantics
// are transferred; unavailable behavior cannot return successful empty substitutes.
export module analyzers_new.model:Program;
import std;
export import :ModelTypes;
export import :LanguageID;
export import :Options;
export import :TransactionInfo;

export namespace ghidra::program::model::listing {

/// Preserve the source Program aggregate and explicit domain-event flush boundaries.
class Program {
public:
    /// Original option-group name used for all registered analyzer enablement/settings.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    static constexpr std::string_view ANALYSIS_PROPERTIES = "Analyzers";
    /// Destroy a concrete Program through its source boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual ~Program() = default;
    /// Original processor-defined code-address property map.
    static constexpr std::string_view CODE_MAP_NAME = "CodeMap";
    /// Original cold-function-entry property map.
    static constexpr std::string_view COLD_ENTRY_MAP_NAME = "ColdEntries";
    /// Original general Program information property list.
    static constexpr std::string_view PROGRAM_INFO = "Program Information";
    /// Read source listing manager. @return Program-owned manager reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual Listing& getListing() const = 0;
    /// Read source function manager. @return Program-owned manager reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual FunctionManager& getFunctionManager() const = 0;
    /// Read source symbol table. @return Program-owned manager reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual symbol::SymbolTable& getSymbolTable() const = 0;
    /// Read source reference manager. @return Program-owned graph manager.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual symbol::ReferenceManager& getReferenceManager() const = 0;
    /// Read source memory. @return Program-owned memory view and bytes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual mem::Memory& getMemory() const = 0;
    /// Read source program data-type manager. @return Program-owned type graph manager.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual data::DataTypeManager& getDataTypeManager() const = 0;
    /// Read source bookmarks. @return Program-owned bookmark manager.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual BookmarkManager& getBookmarkManager() const = 0;
    /// Read source relocation table. @return Program-owned table.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual reloc::RelocationTable& getRelocationTable() const = 0;
    /// Read language/processor model. @return Program-owned language reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual lang::Language& getLanguage() const = 0;
    /// Read exact source language value. @return Immutable language identifier.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual lang::LanguageID getLanguageID() const = 0;
    /// Read selected compiler model. @return Program-owned compiler specification.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual lang::CompilerSpec& getCompilerSpec() const = 0;
    /// Read program namespace factory. @return Program-owned space factory.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual address::AddressFactory& getAddressFactory() const = 0;
    /// Read processor context manager. @return Program-owned masked register state.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual ProgramContext& getProgramContext() const = 0;
    /// Read program storage pointer bytes. @return Compiler/user-selected pointer width.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual int getDefaultPointerSize() const = 0;
    /// Read mapped memory minimum. @return Source address or null when unmapped.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual address::AddressPtr getMinAddress() const = 0;
    /// Read mapped memory maximum. @return Source address or null when unmapped.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual address::AddressPtr getMaxAddress() const = 0;
    /// Read preferred image base. @return Original source base object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual address::AddressPtr getImageBase() const = 0;
    /// Read Program domain-object name. @return Source display text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual std::string getName() const = 0;
    /// Read loader format identity. @return Original source format string.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual std::string getExecutableFormat() const = 0;
    /// Read source compiler opinion text. @return Original compiler description.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual std::string getCompiler() const = 0;
    /// Read source global scope. @return Stable Program-owned namespace identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual symbol::NamespacePtr getGlobalNamespace() const = 0;
    /// Read a source register by name. @param name Exact/canonical register key. @return Register identity or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual lang::RegisterPtr getRegister(std::string_view name) const = 0;
    /// Resolve the largest source register beginning at an address.
    /// @param address Non-null address whose minimum register byte is queried.
    /// @return Largest containing register, or null when no register begins there.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java (getRegister(Address))
    virtual lang::RegisterPtr getRegister(address::AddressPtr const& address) const = 0;
    /// Resolve the source register with an exact byte size at an address.
    /// @param address Non-null register-space address to query.
    /// @param size Positive register size in bytes; exact-size matching is required.
    /// @return Matching register, or null when no register has that address and size.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java (getRegister(Address,int))
    virtual lang::RegisterPtr getRegister(address::AddressPtr const& address, std::int32_t size) const = 0;
    /// Resolve a p-code variable node to its corresponding language register.
    /// @param varnode Nullable raw variable node; its storage address and size select the register.
    /// @return Matching register, or null for a null/non-register/unmapped variable node.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java (getRegister(Varnode))
    virtual lang::RegisterPtr getRegister(pcode::VarnodePtr const& varnode) const = 0;
    /// Read optional named address marks. @param name Source property map key. @return Stored map identity or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual ghidra::program::model::util::AddressSetPropertyMapPtr getAddressSetPropertyMap(std::string_view name) const = 0;
    /// Create named source address marks. @param name Unique map key. @return New map identity; duplicate names throw.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual ghidra::program::model::util::AddressSetPropertyMapPtr createAddressSetPropertyMap(std::string name) = 0;
    /// Read named source option collection. @param propertyListName Program/analysis property group. @return Program-owned options.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual ghidra::framework::options::Options& getOptions(std::string_view propertyListName) const = 0;
    /// Read active source transaction. @return Active transaction reference; implementations reject missing transaction rather than invent an ID.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual ghidra::framework::model::TransactionInfo& getCurrentTransactionInfo() const = 0;
    /// Begin source nested transaction. @param description Transaction label. @return Source transaction token.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual int startTransaction(std::string description) = 0;
    /// Complete source nested transaction. @param transactionID Token from startTransaction. @param commit Commit request, subject to enclosing abort state.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual void endTransaction(int transactionID, bool commit) = 0;
    /// Synchronously deliver ordinary source domain events; private queues have separate buffers.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual void flushEvents() = 0;
    /// Create a separately buffered source event queue. @param listener Retained recipient. @param delayMillis Source maximum batching delay. @return Queue identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual std::shared_ptr<ghidra::framework::model::EventQueueID> createPrivateEventQueue(const std::shared_ptr<ghidra::framework::model::DomainObjectListener>& listener, int delayMillis) = 0;
    /// Synchronously deliver one private queue in source emission order. @param eventQueueID Previously created queue; other buffers remain independent.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual void flushPrivateEventQueue(const std::shared_ptr<ghidra::framework::model::EventQueueID>& eventQueueID) = 0;
    /// Remove one source private queue. @param eventQueueID Existing queue identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual bool removePrivateEventQueue(const std::shared_ptr<ghidra::framework::model::EventQueueID>& eventQueueID) = 0;
    /// Detect an active transaction that has already terminated/aborted. @return Source transaction termination state used to stop auto-analysis safely.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObject.java
    virtual bool hasTerminatedTransaction() const = 0;
    /// Subscribe an ordinary source domain listener. @param listener Identity-bearing recipient retained until removal.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual void addListener(const std::shared_ptr<ghidra::framework::model::DomainObjectListener>& listener) = 0;
    /// Remove an ordinary source recipient by identity. @param listener Previously added recipient.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual void removeListener(const std::shared_ptr<ghidra::framework::model::DomainObjectListener>& listener) = 0;
    /// Subscribe source Program closure cleanup. @param listener Owning native equivalent of DomainObjectClosedListener.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual void addCloseListener(std::function<void()> listener) = 0;
    /// Read domain-object lifecycle. @return True after source Program closure.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Program.java
    virtual bool isClosed() const = 0;
};
}
