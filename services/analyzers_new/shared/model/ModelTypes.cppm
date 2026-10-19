// Module purpose: declare identity-bearing model references before Java's recursive
// Program/listing/symbol interfaces are defined. These are native ownership mappings,
// not concrete entity implementations or substitutes for pending manager behavior.
export module analyzers_new.model:ModelTypes;
import std;
export import :AddressSet;
export import :FlowOverride;
export import analyzers_new.SourceType;

export namespace ghidra::program::model::listing {
class Program; class Listing; class CodeUnit; class Instruction; class Data;
class Function; class FunctionManager; class ProgramContext; class BookmarkManager;
/// Stable bookmark value shared across Program and manager module boundaries.
class Bookmark {
    /// Address where the annotation is attached.
    address::AddressPtr address_;
    /// Source bookmark kind identifier.
    std::string type_;
    /// Source category key for same-kind entries at an address.
    std::string category_;
    /// User-facing annotation retained independently from the category key.
    std::string comment_;
public:
    /// Construct one bookmark identity.
    /// @param address Mapped Program address. @param type Bookmark type. @param category Source category.
    /// @param comment Annotation text.
    Bookmark(address::AddressPtr address, std::string type, std::string category, std::string comment)
        : address_(std::move(address)), type_(std::move(type)), category_(std::move(category)), comment_(std::move(comment)) {}
    /// Return attachment address. @return Retained address identity.
    address::AddressPtr getAddress() const { return address_; }
    /// Return source bookmark type. @return Exact stored type text.
    std::string getType() const { return type_; }
    /// Return source bookmark category. @return Exact stored category text.
    std::string getCategory() const { return category_; }
    /// Return current annotation. @return Current comment text.
    std::string getComment() const { return comment_; }
    /// Replace annotation text while retaining the address/type/category key.
    /// @param comment New comment value.
    void setComment(std::string comment) { comment_ = std::move(comment); }
};
/// Nullable identity-bearing instruction reference.
using InstructionPtr = std::shared_ptr<Instruction>;
/// Nullable identity-bearing data reference.
using DataPtr = std::shared_ptr<Data>;
/// Nullable identity-bearing common listing unit reference.
using CodeUnitPtr = std::shared_ptr<CodeUnit>;
/// Nullable identity-bearing function reference.
using FunctionPtr = std::shared_ptr<Function>;
/// Nullable identity-bearing bookmark reference.
using BookmarkPtr = std::shared_ptr<Bookmark>;
}
export namespace ghidra::program::model::symbol {
class Reference; class ReferenceManager; class Symbol; class SymbolTable; class Namespace;
/// Nullable source Reference identity.
using ReferencePtr = std::shared_ptr<Reference>;
/// Nullable source Symbol identity.
using SymbolPtr = std::shared_ptr<Symbol>;
/// Nullable namespace identity; Program retains its parent hierarchy.
using NamespacePtr = std::shared_ptr<Namespace>;
}
export namespace ghidra::program::model::mem {
class Memory; class MemoryBlock; class MemBuffer;
/// Nullable memory-block identity.
using MemoryBlockPtr = std::shared_ptr<MemoryBlock>;
}
export namespace ghidra::program::model::data {
class DataType; class DataTypeManager; class DataOrganization; class PointerDataType;
/// Nullable immutable data-type identity.
using DataTypePtr = std::shared_ptr<DataType>;
/// Nullable concrete pointer-type identity.
using PointerDataTypePtr = std::shared_ptr<PointerDataType>;
}
export namespace ghidra::program::model::lang {
class Language; class LanguageID; class CompilerSpec; class CompilerSpecID;
class Register; class RegisterValue; class AddressLabelInfo; class PcodeInjectLibrary;
class InjectPayload; class InjectPayloadCallfixup;
/// Nullable language-register identity.
using RegisterPtr = std::shared_ptr<Register>;
/// Nullable masked register-context value.
using RegisterValuePtr = std::shared_ptr<RegisterValue>;
/// Nullable language-supplied default label metadata.
using AddressLabelInfoPtr = std::shared_ptr<AddressLabelInfo>;
/// Nullable p-code injection payload.
using InjectPayloadPtr = std::shared_ptr<InjectPayload>;
}
export namespace ghidra::program::model::address { class AddressFactory; }
export namespace ghidra::program::model::pcode {
class Varnode; class PcodeOp;
/// Nullable original p-code storage node.
using VarnodePtr = std::shared_ptr<Varnode>;
/// Nullable original p-code operation.
using PcodeOpPtr = std::shared_ptr<PcodeOp>;
}
export namespace ghidra::program::model::reloc { class Relocation; class RelocationTable; }
export namespace ghidra::framework::options { class Options; }
export namespace ghidra::framework::model { class TransactionInfo; class DomainObjectListener; class EventQueueID; }
export namespace ghidra::program::model::util {
class AddressSetPropertyMap;
/// Nullable address-property map reference retained by the Program.
using AddressSetPropertyMapPtr = std::shared_ptr<AddressSetPropertyMap>;
}
