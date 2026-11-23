// Module purpose: This module defines the portable provider contracts and value records consumed and produced by the
// standalone native decompiler. It keeps architecture, instruction, function-body, and provenance boundaries
// independent of project storage and RPC rendering.
export module decompiler;

import std;
export import recode.core;

export namespace recode::decompiler {

/// Re-exports the canonical storage value used by p-code and ABI boundaries.
using Storage = recode::core::StorageLocation;

/// Re-exports the canonical p-code operation used by Sleigh and decompiler providers.
using PcodeOperation = recode::core::PcodeOp;

/// Re-exports the canonical opcode enumeration used by provider operations.
using PcodeOpcode = recode::core::PcodeOpcode;

/// Re-exports the canonical decoder snapshot shared by Sleigh and the native frontend.
using Instruction = recode::core::DecodedInstruction;

/// Re-exports the canonical decoder failure value.
using ProviderError = recode::core::DecodeError;

/// Selects the integer representation used by the native C printer.
///
/// The values mirror the original decompiler's `Datatype::encodeIntegerFormat`
/// contract: zero means no forced representation and the remaining values
/// select hexadecimal, decimal, octal, binary, or character output.
enum class DisplayFormat {
    none,
    hexadecimal,
    decimal,
    octal,
    binary,
    character,
};

/// Selects the native NaN simplification policy for one provider session.
/// Original option source: `Ghidra/Features/Decompiler/src/decompile/cpp/options.cc`,
/// `OptionNanIgnore`, and the `<nanignore>` option in compiler specifications.
enum class NanHandling {
    native_default,
    none,
    compare,
    all,
};

/// Describes analysis options that were previously supplied by XML command
/// streams. The provider applies these before native action construction so
/// they affect the same flow, heritage, and transformation passes as the
/// original `option` commands.
struct AnalysisOptions {
    /// Propagates mapped read-only memory values into integer or floating constants.
    bool readonly_propagate = false;
    /// Forces the default integer representation in the native C printer.
    DisplayFormat integer_format = DisplayFormat::none;
    /// Selects the native NaN simplification policy, or preserves its default.
    NanHandling nan_handling = NanHandling::native_default;
    /// Disables explicit C casts and lets the native printer emit its visible warning comment.
    bool disable_cast_printing = false;
    /// Enables targeted C++ compatibility syntax for conversions that C permits implicitly but C++ rejects.
    bool cpp_features_enabled = false;
    /// Overrides the maximum number of flowed instructions when set; zero intentionally stops at function entry.
    std::optional<std::uint32_t> maximum_instructions;
    /// Keeps instruction-limit exhaustion recoverable when false; the native default treats it as fatal.
    bool instruction_limit_error = true;
};

/// Describes one dynamic constant display conversion from the provider.
/// Original command source: `Ghidra/Features/Decompiler/src/decompile/cpp/ifacedecomp.cc`,
/// `IfcMapconvert::execute` and `IfcForceFormat::execute`.
struct ConstantFormatDescription {
    /// Address of the p-code operation whose dynamic hash identifies the use.
    std::uint64_t pcode_address = 0;
    /// Constant value selected by the original varnode command.
    std::uint64_t value = 0;
    /// Dynamic hash associated with the selected p-code use.
    std::uint64_t hash = 0;
    /// Integer representation forced for this use.
    DisplayFormat format = DisplayFormat::none;
    /// Optional encoded-constant width used to disambiguate same-value uses.
    std::uint32_t size = 0;
};

/// Provides decoded instructions to the decompiler's Translate boundary.
class PcodeProvider {
public:
    /// Releases the provider through its interface.
    virtual ~PcodeProvider() = default;

    /// Decodes the instruction beginning at `address`.
    [[nodiscard]] virtual std::expected<Instruction, ProviderError> decode(std::uint64_t address) const = 0;

    /// Returns user-defined p-code operation names in CALLOTHER selector order.
    /// Providers without language metadata keep the empty default and retain generated fallback names.
    /// @return User-op names indexed by the selector stored in CALLOTHER input zero.
    [[nodiscard]] virtual std::vector<std::string> user_operation_names() const {
        return {};
    }
};

/// Describes a contiguous memory range with provider-defined access semantics.
struct MemoryRangeDescription {
    /// Address space containing the provider range; empty selects the architecture data space.
    std::string space = "ram";
    /// First byte whose access semantics are described by this range.
    std::uint64_t first = 0;
    /// Number of contiguous bytes covered by the range.
    std::uint64_t size = 0;
};

/// Supplies bytes and immutable memory metadata to the native LoadImage boundary.
class MemoryProvider {
public:
    /// Releases the provider through its interface.
    virtual ~MemoryProvider() = default;

    /// Reads exactly `size` bytes beginning at `address`.
    [[nodiscard]] virtual std::expected<std::vector<std::uint8_t>, ProviderError> read(std::uint64_t address,
                                                                                       std::size_t size) const = 0;

    /// Reads exactly `size` bytes in `space` beginning at `address`.
    ///
    /// The default forwards to the original offset-only contract so existing
    /// providers remain source-compatible and retain their existing behavior
    /// while multi-space providers can distinguish otherwise-identical offsets.
    [[nodiscard]] virtual std::expected<std::vector<std::uint8_t>, ProviderError>
    read(std::string_view space, std::uint64_t address, std::size_t size) const {
        static_cast<void>(space);
        return read(address, size);
    }

    /// Returns memory ranges whose accesses must retain volatile side effects.
    /// The default is an empty set so existing immutable providers remain valid.
    /// @return Address ranges that must be treated as volatile storage.
    [[nodiscard]] virtual std::vector<MemoryRangeDescription> volatile_ranges() const {
        return {};
    }

    /// Returns mapped bytes that are immutable for the lifetime of this provider.
    /// The native engine can use this metadata with its readonly-propagation option to fold known values.
    /// @return Address ranges whose bytes cannot change during decompilation.
    [[nodiscard]] virtual std::vector<MemoryRangeDescription> readonly_ranges() const {
        return {};
    }

    /// Optionally restricts which immutable ranges may be folded into constants when readonly propagation is enabled.
    /// An unset value preserves the default behavior where every range from `readonly_ranges()` is eligible.
    /// @return An additional allow-list for value propagation, or no restriction.
    [[nodiscard]] virtual std::optional<std::vector<MemoryRangeDescription>> readonly_propagation_ranges() const {
        return std::nullopt;
    }
};

/// Classifies a provider symbol so data objects are not mistaken for functions.
enum class SymbolKind {
    function,
    data,
};

/// Describes one externally supplied symbol, function name, or data object.
struct SymbolDescription {
    std::uint64_t address = 0;
    std::string name;
    std::string namespace_name;
    SymbolKind kind = SymbolKind::function;
    std::uint32_t size = 0;
    std::string type_name;
    bool read_only = false;
    /// Forces the integer representation for this mapped data symbol.
    DisplayFormat display_format = DisplayFormat::none;
    /// Names the provider address space containing this symbol. An empty value
    /// selects the architecture data space for compatibility with older
    /// providers.
    std::string space;
    /// Stable database identity for this symbol. Equal non-zero identities
    /// share one native Symbol and may have multiple mapped addresses.
    std::uint64_t identity = 0;
    /// True when the provider's data type comes from a trusted declaration and must survive native type recovery.
    bool type_is_authoritative = false;
    /// Optional identity of an earlier symbol to which this mapping is an
    /// alias. This permits aliases to use different provider names while
    /// retaining one native variable identity.
    std::uint64_t alias_identity = 0;
    /// Marks a global data object whose imported Ghidra interpretation is a string.
    bool string_data = false;
    /// Marks an exact data symbol explicitly referenced by the current function's analyzed instruction body.
    bool referenced_data_target = false;
    /// Nonzero byte distance to a distinct selected string inside the declared extent. Only an aligned
    /// function-pointer array prefix can use this request-local limit; it never changes the declared project type.
    std::uint32_t array_extent_limit = 0;
};

/// Describes an inclusive P-code access or an address constant that may lead to a global access.
struct DataAccessDescription {
    /// Address space containing the observed access; empty only when the final P-code access space is unresolved.
    std::string space;
    /// First byte touched, or the exact candidate address when the access space is unresolved.
    std::uint64_t first = 0;
    /// Last byte touched by the access, inclusive; equal to `first` for an unresolved address candidate.
    std::uint64_t last = 0;
    /// True when this is an address constant whose eventual access space is computed indirectly by P-code.
    bool address_space_unresolved = false;
};

/// Supplies symbols independently of the loader or database implementation.
class SymbolProvider {
public:
    /// Releases the provider through its interface.
    virtual ~SymbolProvider() = default;

    /// Returns a symbol at `address`, if one is known.
    [[nodiscard]] virtual std::optional<SymbolDescription> symbol_at(std::uint64_t address) const = 0;

    /// Returns all symbols that must be installed before flow analysis starts.
    /// Providers that only support address lookup may retain the default empty result.
    [[nodiscard]] virtual std::vector<SymbolDescription> symbols() const {
        return {};
    }

    /// Selects symbols needed for a function's already-decoded memory accesses.
    /// Existing providers keep their established installation behavior unless they can safely narrow data symbols.
    /// @param accesses Inclusive P-code storage and fixed-address memory ranges for this function body.
    /// @return Function symbols plus relevant data symbols, or all symbols by default for compatibility.
    [[nodiscard]] virtual std::vector<SymbolDescription>
    symbols_for_data_accesses(std::span<const DataAccessDescription> accesses) const {
        static_cast<void>(accesses);
        return symbols();
    }
};

/// Classifies an externally supplied type declaration.
enum class TypeKind {
    void_type,
    unknown, ///< Preserves width-only types without asserting signedness or value semantics.
    boolean,
    signed_integer,
    unsigned_integer,
    floating_point,
    unicode_character,
    pointer,
    array,
    structure,
    union_type,
    typedef_type,
    enumeration,
    function_definition,
};

/// Describes one field in an externally supplied structure or union.
struct TypeFieldDescription {
    std::string name;
    std::string type_name;
    std::uint32_t offset = 0;
};

/// Describes one named value in an externally supplied enumeration.
struct TypeEnumValueDescription {
    std::string name;
    std::int64_t value = 0;
};

/// Describes one contiguous bitfield group member in an externally supplied structure.
/// Members with the same group are packed into one native storage unit in declaration order.
struct TypeBitFieldDescription {
    std::string name;
    std::string type_name;
    std::uint32_t bit_count = 0;
    std::uint32_t group = 0;
    /// Byte offset of the bit-field's storage within its containing structure.
    std::uint32_t byte_offset = 0;
    /// Least-significant-bit offset within the storage described by `byte_offset` and `storage_length`.
    std::uint32_t bit_offset = 0;
    /// Number of bytes in the bit-field's storage unit for an explicitly laid-out provider structure.
    std::uint32_t storage_length = 0;
};

/// Describes one named parameter in a provider-owned function type.
struct TypeFunctionParameterDescription {
    std::string name;
    std::string type_name;
};

/// Describes the callable ABI and ordered parameter types of a function-definition datatype.
struct TypeFunctionSignatureDescription {
    std::string return_type;
    std::string calling_convention;
    std::vector<TypeFunctionParameterDescription> parameters;
    bool variadic{};
    bool no_return{};
};

/// Describes an externally supplied type declaration.
struct TypeDescription {
    std::string name;
    std::uint32_t size = 0;
    /// Optional source declaration retained by the frontend for emitted type
    /// declarations. The native type name remains the provider identifier.
    std::string declaration;
    TypeKind kind = TypeKind::signed_integer;
    bool signed_value = true;
    std::string element_type;
    std::uint32_t element_count = 0;
    std::vector<TypeFieldDescription> fields;
    std::vector<TypeBitFieldDescription> bitfields;
    std::vector<TypeEnumValueDescription> enum_values;
    /// Forces the integer representation for values of this type.
    DisplayFormat display_format = DisplayFormat::none;
    /// Names the containing type for a database relative pointer. Empty means
    /// this is an ordinary pointer and `relative_offset` is ignored.
    std::string relative_parent_type;
    /// Byte offset of the pointed-to value within `relative_parent_type`.
    std::int32_t relative_offset = 0;
    /// Explicit byte alignment supplied with a canonical project type; zero lets the native layout infer it.
    std::uint32_t alignment = 0;
    /// Uses exact field and bit ranges instead of native declaration-order packing.
    bool explicit_bitfield_layout = false;
    /// Preserves provider field byte offsets and declared size instead of applying host-native struct padding.
    bool explicit_layout = false;
    /// Full ABI signature for function-definition types used by callback and vtable pointers.
    std::optional<TypeFunctionSignatureDescription> function_signature;
};

/// Supplies primitive, typedef, array, and structure declarations.
class TypeProvider {
public:
    /// Releases the provider through its interface.
    virtual ~TypeProvider() = default;

    /// Resolves a type by its provider-defined name.
    [[nodiscard]] virtual std::optional<TypeDescription> type_named(std::string_view name) const = 0;
};

/// Describes one externally supplied parameter and its native storage.
struct PrototypeParameterDescription {
    /// Source-level name retained for native parameter and generated declaration output.
    std::string name;
    /// Native type spelling used to render the logical parameter value.
    std::string type_name;
    /// One ABI storage location for a directly represented parameter, when present.
    std::optional<Storage> storage;
    /// Optional ordered storage pieces for an ABI-split parameter. Pieces are
    /// listed most-significant first, matching `JoinRecord` and
    /// `ParameterPieces::assignAddressFromPieces` in the native decompiler.
    /// An empty vector preserves the single-location `storage` contract.
    std::vector<Storage> storage_pieces;
    /// Marks storage as a pointer to the logical value, matching Ghidra's `ParameterPieces::indirectstorage`.
    bool indirect_storage{};
    /// Marks this input as the implicit object receiver, even when the selected ABI model does not infer it.
    bool this_pointer{};
};

/// Describes a function prototype independently of compiler-spec XML.
struct PrototypeDescription {
    std::string calling_convention = "default";
    std::string return_type = "void";
    std::optional<Storage> return_storage;
    /// Optional ordered storage pieces for an ABI-split return value. Pieces
    /// are listed most-significant first; an empty vector preserves the
    /// single-location `return_storage` contract. The provider must not set
    /// both fields for the same return value.
    std::vector<Storage> return_storage_pieces;
    std::vector<PrototypeParameterDescription> parameters;
    /// Treat calls to this function as non-returning.
    bool no_return = false;
    /// Inline the full function body when no call-fixup is supplied.
    bool inline_function = false;
    /// Mark all declared parameters as fixed and any later call arguments as variadic.
    bool variadic = false;
    /// Leave the fixed input map open so native analysis can recover arguments omitted by the provider.
    bool infer_inputs = false;
    /// Associates a provider-registered call-fixup with this function.
    std::optional<std::string> call_fixup;
    /// Supplies the ABI register or memory location for a hidden structure return pointer.
    std::optional<Storage> hidden_return_storage;
    /// The root is an exact direct-JMP thunk whose ABI is forwarded from its callee, including its return value.
    bool direct_tail_thunk{};
};

/// Describes one parameter recovered from the native function prototype after action analysis.
struct RecoveredParameterDescription {
    /// Recovered parameter name; this may be empty when the binary has no stable name evidence.
    std::string name;
    /// Native data-type name inferred or retained for this logical parameter.
    std::string type_name;
    /// One representable storage location; absent for invalid or split join-space locations.
    std::optional<Storage> storage;
    /// True when this parameter is the implicit object pointer identified by the calling convention.
    bool this_pointer{};
    /// True when this parameter is an implicit pointer used to return a structure by reference.
    bool hidden_return{};
};

/// Captures the native compiler model and parameter facts produced by decompilation.
struct RecoveredPrototypeDescription {
    /// Final `FuncProto` model name after native action analysis; this can be `default` or `unknown`.
    std::string calling_convention;
    /// Recovered return data-type name, such as `void`, `int`, or `char *`.
    std::string return_type;
    /// One representable return storage location, absent for void or joined locations.
    std::optional<Storage> return_storage;
    /// Ordered native parameter descriptions, including implicit parameters when the model exposes them.
    std::vector<RecoveredParameterDescription> parameters;
    /// True when the native prototype is variadic.
    bool variadic{};
};

/// Supplies calling conventions, parameters, and return-value declarations.
class PrototypeProvider {
public:
    /// Releases the provider through its interface.
    virtual ~PrototypeProvider() = default;

    /// Prefetches a caller-bounded set before metadata installation; providers without batch lookup may ignore it.
    /// @param addresses Function entry offsets in the current code space; the caller limits each batch to 64.
    virtual void prefetch(std::span<const std::uint64_t> addresses) const { static_cast<void>(addresses); }

    /// Returns the prototype associated with a function address.
    [[nodiscard]] virtual std::optional<PrototypeDescription> prototype_at(std::uint64_t address) const = 0;
};

/// Supplies comments and strings required by high-level output.
class CommentProvider {
public:
    /// Releases the provider through its interface.
    virtual ~CommentProvider() = default;

    /// Returns the comment associated with an instruction or data address.
    [[nodiscard]] virtual std::optional<std::string> comment_at(std::uint64_t address) const = 0;
};

/// Describes an externally supplied local variable and its storage location.
struct VariableDescription {
    /// User-visible variable name restored before C rendering.
    std::string name;
    /// Canonical type spelling resolved by the provider's datatype table.
    std::string type_name;
    /// Physical storage selected for this mapped local; its width may differ from the chosen type width.
    Storage storage;
    /// Stable database identity used when recovered pieces are revisited after
    /// partial merge/split analysis.
    std::uint64_t identity = 0;
    /// Marks an explicitly isolated local whose storage must not be
    /// speculatively merged with a different provider identity.
    bool isolated = false;
    /// First native use address for a mapped local, preserving scope when registers are reused.
    std::optional<std::uint64_t> first_use_address;
};

/// Supplies source-level local names and types for a function.
class VariableProvider {
public:
    /// Releases the provider through its interface.
    virtual ~VariableProvider() = default;

    /// Returns variables associated with a function entry.
    [[nodiscard]] virtual std::vector<VariableDescription> variables_at(std::uint64_t address) const = 0;
};

class FunctionProvider;

/// Describes a recovered direct destination for an indirect call.
struct IndirectCallTargetDescription {
    std::uint64_t call_address = 0;
    std::uint64_t target_address = 0;
};

/// Describes a manually supplied jump-table model.
struct JumpTableDescription {
    std::uint64_t branch_address = 0;
    std::vector<std::uint64_t> target_addresses;
    std::optional<std::uint64_t> normalized_switch_address;
    std::uint64_t normalized_switch_hash = 0;
    std::uint64_t starting_value = 0;
};

/// Describes a raw p-code flow override at one instruction address.
struct FlowOverrideDescription {
    std::uint64_t address = 0;
    std::string type;
};

/// Describes a destination replacement for a call, branch, or callother override.
struct DestinationOverrideDescription {
    std::uint64_t address = 0;
    std::uint64_t target_address = 0;
    std::string type;
};

/// Describes a forced branch destination used after raw flow is emitted.
struct ForceGotoDescription {
    std::uint64_t address = 0;
    std::uint64_t target_address = 0;
};

/// Groups all flow corrections belonging to one function body.
struct FlowDescription {
    std::vector<IndirectCallTargetDescription> indirect_call_targets;
    std::vector<JumpTableDescription> jump_tables;
    std::vector<FlowOverrideDescription> flow_overrides;
    std::vector<DestinationOverrideDescription> destination_overrides;
    std::vector<ForceGotoDescription> force_gotos;
};

/// Supplies function-local flow corrections before native analysis begins.
class FlowProvider {
public:
    /// Releases the provider through its interface.
    virtual ~FlowProvider() = default;

    /// Returns flow corrections for a function entry, if any are known.
    [[nodiscard]] virtual std::optional<FlowDescription> flow_at(std::uint64_t address) const = 0;
};

/// Classifies a varnode used by a provider-owned injection payload.
enum class InjectionVarnodeKind {
    storage,
    input,
    output,
};

/// Describes one concrete or context-relative varnode in an injection.
/// Call-fixup contexts normally expose concrete register or memory storage, while
/// input/output kinds are reserved for injection contexts that publish lists.
struct InjectionVarnode {
    InjectionVarnodeKind kind = InjectionVarnodeKind::storage;
    Storage storage;
    std::size_t index = 0;
};

/// Describes one native p-code operation emitted by an injection payload.
struct InjectionOperation {
    std::uint32_t opcode = 0;
    std::optional<InjectionVarnode> output;
    std::vector<InjectionVarnode> inputs;
};

/// Describes a call-fixup that is already expressed as validated p-code records.
struct CallFixupDescription {
    std::string name;
    std::vector<std::string> input_names;
    std::vector<std::string> output_names;
    std::vector<InjectionOperation> operations;
    std::int32_t parameter_shift = 0;
    bool incidental_copy = false;
};

/// Describes a callother-fixup using the same provider p-code representation.
struct CallOtherFixupDescription {
    std::string name;
    std::string output_name;
    std::vector<std::string> input_names;
    std::vector<InjectionOperation> operations;
    /// Identifies the CALLOTHER constant used by the provider p-code stream.
    /// The native user-op manager uses this index to attach the registered
    /// payload before flow generation starts.
    std::uint32_t userop_index = 0;
};

/// Supplies declarative call-fixup and callother-fixup payloads.
class InjectionProvider {
public:
    /// Releases the provider through its interface.
    virtual ~InjectionProvider() = default;

    /// Returns call-fixups to register before prototypes are applied.
    [[nodiscard]] virtual std::vector<CallFixupDescription> call_fixups() const = 0;

    /// Returns callother-fixups to register before user operations are analyzed.
    [[nodiscard]] virtual std::vector<CallOtherFixupDescription> call_other_fixups() const {
        return {};
    }
};

/// Groups all external services used by one decompilation session.
struct ProviderContext {
    std::shared_ptr<PcodeProvider> pcode;
    std::shared_ptr<MemoryProvider> memory;
    std::shared_ptr<SymbolProvider> symbols;
    std::shared_ptr<TypeProvider> types;
    std::shared_ptr<PrototypeProvider> prototypes;
    std::shared_ptr<CommentProvider> comments;
    std::shared_ptr<VariableProvider> variables;
    std::shared_ptr<FlowProvider> flow;
    std::shared_ptr<FunctionProvider> functions;
    std::shared_ptr<InjectionProvider> injections;
    /// Replaces XML `option` commands for this decompilation session.
    AnalysisOptions analysis_options;
    /// Replaces XML dynamic constant-format commands for this session.
    std::vector<ConstantFormatDescription> constant_formats;
};

/// Stores one address-space description used to construct the engine model.
struct SpaceDescription {
    std::string name;
    std::uint32_t address_size = 8;
    std::uint32_t word_size = 1;
    bool big_endian = false;
    std::int32_t index = -1;
    std::int32_t delay = 0;
    bool physical = true;
    /// If non-empty, construct this processor space as an overlay of the
    /// named provider space. The base must be declared in the same context.
    std::string overlay_base;
};

/// Stores one named register location used by prototype and type providers.
struct RegisterDescription {
    std::string name;
    Storage location;
    /// Preferred logical lane widths for vector-register values of this register's size, in bytes.
    std::vector<std::uint32_t> vector_lane_sizes;
};

/// Supplies architecture facts independently of any machine-code decoder.
struct ArchitectureDescription {
    std::string name = "provider-architecture";
    std::vector<SpaceDescription> spaces;
    std::vector<RegisterDescription> registers;
    /// Processor state guaranteed at every function entry by the selected ABI/compiler specification.
    /// These values seed the function's register SSA graph before its first instruction.
    std::vector<std::pair<std::string, std::uint64_t>> entry_register_defaults;
    std::string code_space = "ram";
    std::string data_space = "ram";
    std::string stack_register = "RSP";
    std::string calling_convention = "default";
    /// Names the ABI represented by the compiler-spec default when its internal model name is generic.
    std::string default_calling_convention = "default";
    std::uint32_t pointer_size = 8;
    /// Width of the architecture's native wchar_t, in bytes, used by Ghidra string-copy recovery.
    std::uint32_t wchar_size = 4;
};

/// Provides an x86-64 provider description whose register offsets match the x86 Sleigh language.
/// It includes the Windows ABI's four positional XMM argument aliases as well as GP registers.
[[nodiscard]] inline ArchitectureDescription make_x86_64_architecture() {
    ArchitectureDescription result;
    result.name = "x86-64 analysis";
    result.spaces = {{"const", 8, 1, false, 0, 0, true},
                     {"ram", 8, 1, false, 2, 0, true},
                     {"register", 8, 1, false, 3, 0, true},
                     {"unique", 8, 1, false, 4, 0, true}};
    const auto registers = std::array{std::pair{std::string_view{"RAX"}, std::uint64_t{0x00}},
                                      std::pair{std::string_view{"RCX"}, std::uint64_t{0x08}},
                                      std::pair{std::string_view{"RDX"}, std::uint64_t{0x10}},
                                      std::pair{std::string_view{"RBX"}, std::uint64_t{0x18}},
                                      std::pair{std::string_view{"RSP"}, std::uint64_t{0x20}},
                                      std::pair{std::string_view{"RBP"}, std::uint64_t{0x28}},
                                      std::pair{std::string_view{"RSI"}, std::uint64_t{0x30}},
                                      std::pair{std::string_view{"RDI"}, std::uint64_t{0x38}},
                                      std::pair{std::string_view{"R8"}, std::uint64_t{0x80}},
                                      std::pair{std::string_view{"R9"}, std::uint64_t{0x88}},
                                      std::pair{std::string_view{"R10"}, std::uint64_t{0x90}},
                                      std::pair{std::string_view{"R11"}, std::uint64_t{0x98}},
                                      std::pair{std::string_view{"R12"}, std::uint64_t{0xa0}},
                                      std::pair{std::string_view{"R13"}, std::uint64_t{0xa8}},
                                      std::pair{std::string_view{"R14"}, std::uint64_t{0xb0}},
                                      std::pair{std::string_view{"R15"}, std::uint64_t{0xb8}}};
    for (const auto [name, offset] : registers)
        result.registers.push_back({std::string(name), {"register", offset, 8}});
    // The Windows compiler spec records these architectural effects by name; preserve their real Sleigh storage so
    // its global and unaffected lists can be validated by the provider-backed translation layer.
    result.registers.push_back({"DF", {"register", 0x20a, 1}});
    // x86-64.pspec's <tracked_set> establishes the ABI-required clear direction flag at function entry.
    result.entry_register_defaults.emplace_back("DF", 0U);
    result.registers.push_back({"GS_OFFSET", {"register", 0x118, 8}});
    result.registers.push_back({"MXCSR", {"register", 0x1094, 4}});
    // Windows x64 selects one XMM or GP register per argument slot based on the parameter type.
    for (std::uint64_t index = 0; index < 16; ++index) {
        // ia.sinc reserves a 16-byte vector row followed by four 4-byte lane slots per XMM register.
        // This makes XMM1 start at 0x1240; packing the names at a 0x10 stride confuses later XMM inputs.
        const std::uint64_t offset = 0x1200U + index * 0x40U;
        const std::string register_name = "XMM" + std::to_string(index);
        result.registers.push_back({register_name, {"register", offset, 16}, {1, 2, 4, 8}});
        if (index < 4) {
            result.registers.push_back({register_name + "_Qa", {"register", offset, 8}});
        }
    }
    result.code_space = "ram";
    result.data_space = "ram";
    result.stack_register = "RSP";
    result.default_calling_convention = "__fastcall";
    result.pointer_size = 8;
    result.wchar_size = 2;
    return result;
}

/// Bundles architecture facts with the processor-context values required by a
/// compiled Sleigh specification. The context owns no decoder, memory image,
/// or installed-file path, so the same value can be used with copied fixtures,
/// environment-resolved artifacts, or a different provider implementation.
struct ArchitectureProviderContext {
    ArchitectureDescription architecture;
    std::vector<std::pair<std::string, std::uint64_t>> processor_context;
};

/// Defines one half-open code interval admitted by a candidate function body.
struct FunctionCodeRange {
    /// First byte address included in this range.
    std::uint64_t start{};
    /// First byte address excluded from this range.
    std::uint64_t end_exclusive{};
};

/// Supplies the function identity and bounded code range for one decompilation.
struct FunctionDescription {
    /// Display name attached to the function's native symbol.
    std::string name = "function";
    /// Entry point used to seed native flow recovery for the function.
    std::uint64_t entry = 0;
    /// Exclusive upper bound used by the native function symbol and legacy contiguous bodies.
    std::uint64_t end = 0;
    /// Requests Clang markup, stable node IDs, and reverse provenance indexes.
    /// Disabled by default so callers that only need legacy artifacts avoid the
    /// additional markup serialization pass.
    bool capture_provenance = false;
    /// Requests the native Ghidra signature pass after normalization.
    bool generate_signature = false;
    /// Encodes GraphSigManager modifiers using the native `(mods << 2) | 1` form.
    std::uint32_t signature_settings = 0x49U;
    /// Controls native data-flow signature iteration count.
    std::int32_t signature_max_iterations = 3;
    /// Controls native control-flow signature iteration count.
    std::int32_t signature_max_block_iterations = 1;
    /// Limits native Varnode overlays when non-zero.
    std::uint32_t signature_max_varnodes = 0;
    /// Optional ordered, non-overlapping half-open body intervals; empty means the legacy contiguous body.
    std::vector<FunctionCodeRange> body_ranges;
    /// Optional ordered instruction starts; when present, decoding is limited to these exact evidence locations.
    std::vector<std::uint64_t> instruction_starts;
    /// Optional owning namespace used when this identity names an exact call target.
    std::string namespace_name;
};

/// Holds the inspectable High P-Code snapshot and a decompiler-local handle to its native IR graph.
///
/// The live native graph remains owned by the `Decompiler` that produced or imported this cache. The versioned JSON
/// form stores a pointer-free graph snapshot using cache-local IDs and named address spaces; importing it into a new
/// `Decompiler` materializes fresh native objects before returning a new local handle. Neither the JSON nor the
/// imported graph depends on native pointers retained by the producing process.
class HighPcodeCache final {
public:
    /// Prevents copying an opaque capability whose address is tied to its retained native graph.
    /// @param source Cache capability whose registered native graph must not be aliased by a second object.
    HighPcodeCache(const HighPcodeCache& source) = delete;

    /// Prevents assignment from replacing the graph identity carried by this capability.
    /// @param source Cache capability whose graph identity must not replace this object's identity.
    /// @return This object by reference; assignment is prohibited to preserve session registration.
    HighPcodeCache& operator=(const HighPcodeCache& source) = delete;

    /// Prevents moving a capability away from the identity registered by its owner session.
    /// @param source Cache capability whose registered graph identity must remain at its original address.
    HighPcodeCache(HighPcodeCache&& source) = delete;

    /// Prevents move assignment from changing the graph identity carried by this capability.
    /// @param source Cache capability whose identity must not be transferred into this object.
    /// @return This object by reference; move assignment is prohibited to preserve session registration.
    HighPcodeCache& operator=(HighPcodeCache&& source) = delete;

    /// Returns the High P-Code text captured with the reusable native graph.
    /// @return Read-only diagnostic text for the cached High P-Code stage; the view remains valid while this cache lives.
    [[nodiscard]] std::string_view high_pcode() const noexcept {
        return high_pcode_;
    }

private:
    friend class Decompiler;

    /// Associates one completed native function graph with the decompiler session that owns it.
    /// @param owner Architecture-session identity; a weak reference lets handles expire with their decompiler.
    /// @param cache_id Monotonic identifier for the graph inside its owning session.
    /// @param function Function identity and bounds whose analyzed graph is retained.
    /// @param high_pcode Readable High P-Code snapshot emitted by the full analysis.
    HighPcodeCache(std::weak_ptr<const std::uint8_t> owner, std::uint64_t cache_id,
                   const FunctionDescription& function, std::string high_pcode)
        : owner_(std::move(owner)), cache_id_(cache_id), function_entry_(function.entry), function_end_(function.end),
          function_name_(function.name), body_ranges_(function.body_ranges),
          instruction_starts_(function.instruction_starts), high_pcode_(std::move(high_pcode)) {}

    /// Non-owning identity of the architecture state that contains the native Funcdata graph.
    std::weak_ptr<const std::uint8_t> owner_;
    /// Identifier used to retrieve the matching graph from the owner session.
    std::uint64_t cache_id_{};
    /// Entry point that owns the cached native graph.
    std::uint64_t function_entry_{};
    /// Exclusive end address used to produce the cached native graph.
    std::uint64_t function_end_{};
    /// Source function name used to produce the cached native graph.
    std::string function_name_;
    /// Non-contiguous body ranges whose flow constraints shaped the cached graph.
    std::vector<FunctionCodeRange> body_ranges_;
    /// Exact instruction starts whose evidence shaped the cached graph.
    std::vector<std::uint64_t> instruction_starts_;
    /// Human-readable snapshot retained for inspection and cache diagnostics.
    std::string high_pcode_;
};

/// Captures one native Varnode identity used by high-level Clang markup.
///
/// The `create_index` is the same identity emitted as the original Ghidra
/// `ATTRIB_VARREF` by `EmitMarkup::tagVariable`, `tagField`, and related
/// methods.  The snapshot is value-owned so callers can inspect provenance
/// after the native Funcdata graph remains private to the Decompiler.
struct VarnodeProvenance {
    std::uint32_t create_index = 0;
    std::string space;
    std::uint64_t offset = 0;
    std::uint32_t size = 0;
    std::optional<std::uint64_t> defining_op;
    std::string high_variable_name;
    std::vector<std::uint64_t> clang_node_ids;
    /// Stable sequence of the PcodeOp encoded by this Varnode when its address space is `iop`.
    std::optional<std::uint64_t> referenced_operation;
    /// Stable HighSymbol storage identity: mapped storage with first use, or dynamic PC plus DynamicHash.
    std::string stable_symbol_identity;
    /// First native use address of this HighSymbol when its selected entry is mapped storage.
    std::optional<std::uint64_t> symbol_first_use_address;
};

/// Captures one block in the native basic-block graph used by High P-Code.
struct HighControlFlowBlockProvenance {
    /// Function-local block identity used by operation and edge references.
    std::uint32_t id{};
    /// Address space of the first original instruction, when the block has one.
    std::string address_space;
    /// Entry instruction address retained as a hint; an empty value means no exact entry is known.
    std::optional<std::uint64_t> entry_address;
};

/// Captures one ordered native control-flow edge and both endpoint slots.
struct HighControlFlowEdgeProvenance {
    /// Source block identity in the owning decompilation result.
    std::uint32_t source_block{};
    /// Target block identity in the owning decompilation result.
    std::uint32_t target_block{};
    /// Outgoing edge ordinal on the source block, preserving parallel edges.
    std::uint32_t outgoing_ordinal{};
    /// Matching incoming edge ordinal on the target block.
    std::uint32_t incoming_ordinal{};
    /// Whether the native graph marks this edge as a loop back edge.
    bool back_edge{};
    /// Whether the native graph marks this edge as part of a loop.
    bool loop_edge{};
    /// Whether the native graph marks this edge as irreducible.
    bool irreducible{};
    /// Whether the native graph marks this edge as an unstructured goto.
    bool goto_edge{};
    /// Whether the native graph marks this edge as a loop exit.
    bool loop_exit{};
    /// Whether the native graph marks this edge as a switch default.
    bool default_switch{};
    /// Native CBRANCH classification, preserving uncertainty rather than guessing from slot order.
    recode::core::DecompilationHighControlFlowConditionState condition_state{
        recode::core::DecompilationHighControlFlowConditionState::unknown};
    /// Native CBRANCH input-one Varnode creation index, when the operation exposes one.
    std::optional<std::uint32_t> branch_condition_value;
    /// Whether the edge is the native true output, absent when the output cannot be identified uniquely.
    std::optional<bool> native_true_edge;
    /// Native PcodeOp Boolean-flip flag retained without polarity normalization.
    std::optional<bool> condition_boolean_flip;
    /// Native PcodeOp fall-through polarity flag, independent of output slot identity.
    std::optional<bool> fallthrough_when_true;
};

/// Associates one MULTIEQUAL operand with its native incoming CFG edge when available.
struct PhiInputProvenance {
    /// Operand ordinal in the original MULTIEQUAL operation.
    std::uint32_t operand_ordinal{};
    /// Incoming block identity for this operand, absent when native correspondence is unavailable.
    std::optional<std::uint32_t> predecessor_block;
    /// Outgoing slot on the predecessor that reaches the phi block, absent when unknown.
    std::optional<std::uint32_t> predecessor_outgoing_ordinal;
    /// Incoming slot on the phi block represented by this operand, absent when unknown.
    std::optional<std::uint32_t> incoming_ordinal;
};

/// Captures one analyzed native PcodeOp and its Varnode edges.
///
/// `sequence` is the native `SeqNum::uniq` value emitted as `ATTRIB_OPREF` by
/// the original Ghidra markup emitter.  `address` is the originating machine
/// instruction address stored in the same native PcodeOp sequence number.
struct PcodeOpProvenance {
    std::uint64_t sequence = 0;
    std::string opcode;
    std::uint32_t opcode_value = 0;
    std::string address_space;
    std::uint64_t address = 0;
    std::optional<std::uint32_t> output_varnode;
    std::vector<std::uint32_t> input_varnodes;
    std::vector<std::uint64_t> clang_node_ids;
    /// Basic block owning this operation in the graph used by High P-Code, when known.
    std::optional<std::uint32_t> parent_block;
    /// Per-operand predecessor edge mapping for MULTIEQUAL; other opcodes leave this empty.
    std::vector<PhiInputProvenance> phi_inputs;
    /// Target address space selected by native LOAD/STORE input zero, when it is resolvable.
    std::optional<std::string> memory_space;
    /// Resolved direct or analyzed indirect callee code-space identity when call specifications provide one.
    std::optional<std::string> call_target_space;
    /// Resolved direct or analyzed indirect callee address used to connect CALL provenance to ABI metadata.
    std::optional<std::uint64_t> call_target_address;
};

/// Captures one stable, selectable or structural node in the native Clang markup tree.
///
/// `id` is stable for the lifetime of one `DecompilationResult` and is suitable
/// for a viewer's click target. `operation_refs` contains the complete set of
/// PcodeOp sequence IDs collected for the nearest statement, not just a
/// preferred single anchor. `originating_addresses` is derived from those
/// operations and is intentionally retained as a set because one source node
/// can span multiple machine instructions.
struct ClangMarkupNodeProvenance {
    std::uint64_t id = 0;
    std::string element;
    std::string content;
    bool selectable = false;
    std::optional<std::uint64_t> parent_id;
    std::optional<std::uint64_t> statement_id;
    std::optional<std::uint32_t> varnode_ref;
    std::optional<std::int64_t> field_offset;
    /// Preserves the emitter's preferred single anchor when one exists.
    std::optional<std::uint64_t> primary_operation_ref;
    std::vector<std::uint64_t> operation_refs;
    std::vector<std::uint64_t> originating_addresses;
};

/// Provides a direct reverse index from one originating ASM address to native operations and markup nodes.
struct InstructionProvenance {
    std::string address_space;
    std::uint64_t address = 0;
    std::uint32_t length = 0;
    std::vector<std::uint64_t> pcode_operations;
    std::vector<std::uint64_t> clang_node_ids;
};

/// Supplies additional function bodies that may be called or inlined by a root function.
class FunctionProvider {
public:
    /// Releases the provider through its interface.
    virtual ~FunctionProvider() = default;

    /// Returns bounded bodies that must be available to the native flow engine.
    [[nodiscard]] virtual std::vector<FunctionDescription> functions() const = 0;

    /// Resolves an exact function identity when a call target has no symbol-provider entry.
    /// Providers should use an indexed lookup and return only an exact entry match.
    [[nodiscard]] virtual std::optional<FunctionDescription> function_at(std::uint64_t address) const {
        static_cast<void>(address);
        return std::nullopt;
    }
};

/// Represents a native jump table recovered before its targets are filtered through a provider body.
struct RecoveredJumpTableDescription {
    /// Address of the indirect branch whose destinations the table models.
    std::uint64_t branch_address{};
    /// Unique destinations recovered from the native table, sorted in ascending address order.
    std::vector<std::uint64_t> target_addresses;
};

/// Reports the concrete artifacts produced by the native analysis pipeline.
struct DecompilationResult {
    std::vector<Instruction> raw_instructions;
    /// Structured jump-table targets preserve destination evidence even when provider body ranges omit case blocks.
    std::vector<RecoveredJumpTableDescription> recovered_jump_tables;
    std::string raw_pcode;
    std::string high_pcode;
    /// Decompiler-local handle for refreshing source output from the completed native High P-Code graph.
    /// This is present only when the root function had a provider-supplied prototype.
    std::shared_ptr<const HighPcodeCache> high_pcode_cache;
    std::string data_flow;
    std::string control_flow;
    std::string ast;
    std::string c_source;
    /// Structured native prototype facts after the decompiler's action pipeline, independent of C printer spelling.
    RecoveredPrototypeDescription recovered_prototype;
    /// Input varnodes and analyzed types from native ParamID, independent of weak seeded root parameter types.
    std::vector<RecoveredParameterDescription> parameter_id_inputs;
    /// XML Clang markup emitted by the native `EmitMarkup` path.
    std::string clang_markup;
    /// Structured Clang nodes with stable per-result IDs and complete origins.
    std::vector<ClangMarkupNodeProvenance> clang_nodes;
    /// Post-analysis native PcodeOps keyed by the markup `opref` sequence.
    std::vector<PcodeOpProvenance> pcode_provenance;
    /// Native Varnodes keyed by the markup `varref` creation index.
    std::vector<VarnodeProvenance> varnode_provenance;
    /// Mapped function-local HighSymbols, including declarations that do not emit selectable varnode markup.
    std::vector<recode::core::VariableDescription> recovered_variables;
    /// Basic blocks from the native graph that owns the captured High P-Code operations.
    std::vector<HighControlFlowBlockProvenance> high_control_flow_blocks;
    /// Ordered edges from that graph, including the matching incoming slot for parallel edges.
    std::vector<HighControlFlowEdgeProvenance> high_control_flow_edges;
    /// Direct reverse index from originating ASM addresses to PcodeOps and nodes.
    std::vector<InstructionProvenance> instruction_provenance;
    /// One debugger source-statement association per decoded instruction; unlike
    /// `instruction_provenance`, this may use data flow or nearest-statement coverage.
    std::vector<recode::core::DecompilationDebugInstructionMapping> debug_instruction_mappings;
    /// Sorted duplicate-preserving native Ghidra feature hashes when requested.
    std::vector<std::uint32_t> signature_features;
    /// Overall 64-bit hash over the sorted native feature sequence.
    std::uint64_t signature_overall_hash = 0;
    /// Direct call addresses emitted by the native signature pass.
    std::vector<std::uint64_t> signature_call_addresses;
    /// Native decompiler status flags accompanying signature generation.
    bool signature_has_unimplemented = false;
    bool signature_has_bad_data = false;
    /// Number of native output-warning calls mirrored to structured WARN records.
    std::uint64_t output_warning_record_count{};
    /// Number of distinct warning comments inserted into the native comment database.
    std::uint64_t output_warning_comment_count{};
    /// Number of error comments found in C output; each is mirrored to required ERROR telemetry during reconciliation.
    std::uint64_t output_error_count{};
    /// Number of warning bodies that could not be retained for final source parity verification.
    std::uint64_t warning_capture_failure_count{};
    /// Number of output-warning calls deduplicated by the native comment database.
    std::uint64_t duplicate_warning_comment_count{};
    /// Number of warning comments actually rendered into the generated C source.
    std::uint64_t rendered_warning_comment_count{};
    /// Number of diagnostic parity mismatches detected during final source reconciliation.
    std::uint64_t diagnostic_reconciliation_mismatch_count{};
};

/// Provides sparse immutable bytes for tests, loaders, and decoder adapters.
class SparseMemory final : public MemoryProvider {
public:
    /// Constructs an empty sparse image.
    SparseMemory() = default;

    /// Constructs an image mapped at `base`.
    /// @param base Address of the first byte in the mapped image.
    /// @param bytes Immutable image bytes beginning at `base`.
    /// @param volatile_ranges Mapped subranges whose loads and stores have volatile semantics.
    /// @param readonly_ranges Mapped subranges whose initialized bytes are immutable.
    SparseMemory(std::uint64_t base, std::vector<std::uint8_t> bytes,
                 std::vector<MemoryRangeDescription> volatile_ranges = {},
                 std::vector<MemoryRangeDescription> readonly_ranges = {})
        : base_(base), bytes_(std::move(bytes)), volatile_ranges_(std::move(volatile_ranges)),
          readonly_ranges_(std::move(readonly_ranges)) {}

    /// Reads a range and rejects overflow or unmapped bytes.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, ProviderError> read(std::uint64_t address,
                                                                               std::size_t size) const override {
        if (address < base_ || address - base_ > bytes_.size() ||
            size > bytes_.size() - static_cast<std::size_t>(address - base_)) {
            return std::unexpected(ProviderError{"Requested memory range is outside SparseMemory"});
        }
        const auto begin = bytes_.begin() + static_cast<std::ptrdiff_t>(address - base_);
        return std::vector<std::uint8_t>(begin, begin + static_cast<std::ptrdiff_t>(size));
    }

    /// Returns the volatile ranges supplied when this image was constructed.
    [[nodiscard]] std::vector<MemoryRangeDescription> volatile_ranges() const override {
        return volatile_ranges_;
    }

    /// Returns the immutable ranges attached to this sparse image.
    [[nodiscard]] std::vector<MemoryRangeDescription> readonly_ranges() const override {
        return readonly_ranges_;
    }

private:
    /// First address represented by `bytes_`.
    std::uint64_t base_ = 0;
    /// Byte snapshot served by exact bounded reads.
    std::vector<std::uint8_t> bytes_;
    /// Ranges whose accesses preserve volatile side effects.
    std::vector<MemoryRangeDescription> volatile_ranges_;
    /// Ranges whose values may be folded when read-only propagation is enabled.
    std::vector<MemoryRangeDescription> readonly_ranges_;
};

/// Adapts the existing Sleigh runtime's public decoder to the provider contract.
class SleighPcodeProvider final : public PcodeProvider {
public:
    /// Loads one compiled SLA and retains the memory/context needed for decoding.
    SleighPcodeProvider(std::filesystem::path sla_path, std::shared_ptr<MemoryProvider> memory,
                        std::vector<std::pair<std::string, std::uint64_t>> context = {});

    /// Releases the opaque decoder state.
    ~SleighPcodeProvider();

    /// Prevents accidental copying of a stateful decoder.
    SleighPcodeProvider(const SleighPcodeProvider&) = delete;

    /// Prevents accidental copying of a stateful decoder.
    SleighPcodeProvider& operator=(const SleighPcodeProvider&) = delete;

    /// Transfers ownership of decoder state.
    SleighPcodeProvider(SleighPcodeProvider&&) noexcept;

    /// Transfers ownership of decoder state.
    SleighPcodeProvider& operator=(SleighPcodeProvider&&) noexcept;

    /// Decodes one instruction through ReCode's Sleigh runtime.
    [[nodiscard]] std::expected<Instruction, ProviderError> decode(std::uint64_t address) const override;

    /// Returns the user-op names declared by the compiled SLA associated with this provider.
    /// @return Names indexed by the selector emitted in CALLOTHER operations.
    [[nodiscard]] std::vector<std::string> user_operation_names() const override;

private:
    class State;
    std::unique_ptr<State> state_;
};

/// Runs the original native flow, SSA, action, and C-printing pipeline.
class Decompiler final {
public:
    /// Constructs a decompiler over explicit provider contracts.
    Decompiler(ArchitectureDescription description, std::shared_ptr<PcodeProvider> provider,
               std::shared_ptr<MemoryProvider> memory);

    /// Constructs a decompiler over the complete external provider context.
    Decompiler(ArchitectureDescription description, ProviderContext context);

    /// Releases the opaque native architecture state.
    ~Decompiler();

    /// Prevents copying native ownership state.
    Decompiler(const Decompiler&) = delete;

    /// Prevents copying native ownership state.
    Decompiler& operator=(const Decompiler&) = delete;

    /// Transfers native ownership state.
    Decompiler(Decompiler&&) noexcept;

    /// Transfers native ownership state.
    Decompiler& operator=(Decompiler&&) noexcept;

    /// Runs bounded raw flow, native action analysis, and C output generation.
    [[nodiscard]] DecompilationResult decompile(const FunctionDescription& function) const;

    /// Re-renders C from a completed High P-Code graph after a same-ABI provider-prototype type update.
    ///
    /// The cache must come from an earlier successful `decompile` call or JSON import on this same object. The new prototype must
    /// preserve the calling convention, storage, parameter names, and other ABI-affecting fields; changed types must
    /// keep their original width and use explicit storage. This path skips decoding, flow, and the full action
    /// pipeline, but reruns native type recovery and cast insertion against the retained High-Pcode graph.
    /// The cached native prototype is updated in place and this call mutates the owning decompiler's printer state.
    /// @param function Same function identity, bounds, and flow constraints used to produce `cache`.
    /// @param cache Decompiler-local High P-Code and native graph handle returned by analysis or JSON import.
    /// @param prototype Updated provider prototype whose type changes are restricted to the existing ABI layout.
    /// @return Newly rendered C source using the cached native IR and updated prototype types.
    /// @throws std::invalid_argument if the cache is foreign, expired, mismatched, or the prototype changes ABI layout.
    /// @throws std::runtime_error if cached type recovery, cast insertion, or C rendering fails.
    [[nodiscard]] std::string redecompile_from_high_pcode(const FunctionDescription& function,
                                                          const HighPcodeCache& cache,
                                                          const PrototypeDescription& prototype) const;

    /// Serializes one live cache's High-Pcode graph and function identity as versioned portable JSON.
    ///
    /// The JSON uses cache-local IDs, named spaces, stable call targets, and decimal offsets instead of native pointers.
    /// Import validates the architecture fingerprint and graph digest, then rebuilds Architecture-owned objects in a
    /// new decompiler. The original C++ handle may expire, but a full re-decompilation invalidates its in-memory graph.
    /// @param cache Cache handle returned by this decompiler's earlier full analysis or JSON import.
    /// @return UTF-8 JSON containing schema/version, function body identity, ABI facts, and the portable IR graph.
    /// @throws std::invalid_argument if the handle is foreign, expired, or no longer identifies a retained graph.
    /// @throws std::length_error if the encoded representation exceeds the supported payload limit.
    [[nodiscard]] std::string serialize_high_pcode_cache(const HighPcodeCache& cache) const;

    /// Deserializes a portable JSON cache into a new graph owned by this decompiler.
    ///
    /// Import validates the schema, architecture fingerprint, graph digest, and graph references, then creates fresh
    /// native objects. The producing process and its `Decompiler` do not need to remain alive; provider decoding and
    /// full flow/action analysis are skipped because the stored graph is the input IR.
    /// @param encoded_json Versioned JSON returned by `serialize_high_pcode_cache`.
    /// @return A new cache handle that can be passed to `redecompile_from_high_pcode` while this graph remains retained.
    /// @throws std::invalid_argument if JSON, architecture, metadata, or graph references are malformed or incompatible.
    /// @throws std::length_error if the input exceeds the supported payload limit.
    [[nodiscard]] std::shared_ptr<const HighPcodeCache>
    deserialize_high_pcode_cache(std::string_view encoded_json);

private:
    class State;
    std::unique_ptr<State> state_;
};

} // namespace recode::decompiler
