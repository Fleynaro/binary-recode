// Module purpose: This module describes explicit ABI register-slot candidates independently of source prototypes.
// A profile records physical locations, logical parameter positions, and value-class alternatives so later endpoint
// analysis can compare caller and callee storage without treating every register as a separate parameter.
export module recode.core.abi_calling_convention;

import std;
import recode.core.diagnostics;
import recode.core.storage_location;

export namespace recode::core {

/// Distinguishes physical argument classes without asserting a recovered source-language type.
enum class AbiValueClass : std::uint8_t {
    /// Integer and pointer values use the general-purpose register slot for a logical position.
    integer_or_pointer,
    /// Scalar floating-point values use the floating-point register slot for a logical position.
    floating_point,
    /// Vector values use a vector-capable register slot when the convention permits direct register passing.
    vector,
};

/// Describes one physical register alternative for a logical ABI argument position.
struct AbiRegisterSlot final {
    /// Zero-based logical argument position shared by register-class alternatives.
    std::uint32_t ordinal{};
    /// Physical value class selecting this register alternative, not a source type conclusion.
    AbiValueClass value_class{AbiValueClass::integer_or_pointer};
    /// Exact register byte range assigned by the active processor language.
    StorageLocation storage;

    /// Compares the position, class, and resolved processor storage exactly.
    friend bool operator==(const AbiRegisterSlot&, const AbiRegisterSlot&) = default;
};

/// Holds one versioned convention interpretation resolved to exact register storage.
struct AbiCallingConventionProfile final {
    /// Stable profile identity included in derived endpoint evidence and graph fingerprints.
    std::string id;
    /// Compiler-spec identity that selects this convention interpretation.
    std::string compiler_spec_id;
    /// Ordered physical register alternatives for the first convention-defined argument positions.
    std::vector<AbiRegisterSlot> argument_register_slots;
    /// Return-register alternatives keyed by the physical value class.
    std::vector<AbiRegisterSlot> return_register_slots;
    /// Exact physical register ranges a conforming callee must preserve across a call under this profile.
    std::vector<StorageLocation> callee_preserved_registers;
    /// Caller-reserved shadow-store size in bytes; this does not itself prove stack argument contents.
    std::uint32_t shadow_space_bytes{};
    /// First stack argument offset from callee-entry stack pointer, when known by the profile.
    std::uint32_t first_stack_argument_offset_from_entry_sp{};
    /// Minimum stack argument alignment in bytes under this profile.
    std::uint32_t stack_argument_alignment{};
    /// Whether variadic/unprototyped floating arguments may be mirrored into the same-position GP register.
    bool variadic_float_register_mirror{};

    /// Compares the exact versioned register and stack-positioning profile.
    friend bool operator==(const AbiCallingConventionProfile&, const AbiCallingConventionProfile&) = default;
};

/// Resolves one processor register name to its exact byte-addressed storage.
using AbiRegisterStorageResolver = std::function<std::optional<StorageLocation>(std::string_view)>;

/// Bounds convention rows before a provider-supplied profile reaches graph publication.
inline constexpr std::size_t maximum_abi_register_slots{256U};
/// Bounds competing convention profiles retained with one immutable DFG export.
inline constexpr std::size_t maximum_abi_calling_convention_profiles{16U};

/// Verifies a resolved convention profile before it can classify raw register observations.
/// @param profile Candidate mapping whose identity, byte storage, classes, and ordinals are checked.
/// @return Success for a bounded well-formed profile, or a diagnostic for malformed convention input.
[[nodiscard]] inline Result<void> validate_abi_calling_convention_profile(const AbiCallingConventionProfile& profile) {
    if (profile.id.empty() || profile.compiler_spec_id.empty() ||
        profile.argument_register_slots.size() > maximum_abi_register_slots ||
        profile.return_register_slots.size() > maximum_abi_register_slots - profile.argument_register_slots.size() ||
        profile.callee_preserved_registers.size() > maximum_abi_register_slots ||
        !std::has_single_bit(profile.stack_argument_alignment))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "An ABI convention profile has invalid identity or bounds"));

    /// Rejects enum values that did not come from the supported value-class vocabulary.
    /// @param value_class Physical slot class to validate before serialization or matching.
    /// @return True only for a declared class alternative.
    const auto valid_value_class = [](AbiValueClass value_class) {
        switch (value_class) {
            case AbiValueClass::integer_or_pointer:
            case AbiValueClass::floating_point:
            case AbiValueClass::vector:
                return true;
        }
        return false;
    };

    /// Rejects invalid storage, unsupported value classes, and duplicate position/class mappings.
    /// @param slots Register alternatives whose class/position pairs must remain unique.
    /// @return Success when every row has exact non-empty storage and a unique logical class position.
    const auto validate_slots = [&](std::span<const AbiRegisterSlot> slots) -> Result<void> {
        std::set<std::pair<std::uint32_t, AbiValueClass>> positions;
        for (const auto& slot : slots) {
            if (slot.storage.space.empty() || slot.storage.size == 0U ||
                slot.storage.size > std::numeric_limits<std::uint64_t>::max() - slot.storage.offset ||
                !valid_value_class(slot.value_class) || !positions.emplace(slot.ordinal, slot.value_class).second)
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    "An ABI convention profile contains empty storage or a duplicate position/class alternative"));
        }
        return {};
    };
    if (const auto valid = validate_slots(profile.argument_register_slots); !valid)
        return valid;
    if (const auto valid = validate_slots(profile.return_register_slots); !valid)
        return valid;

    std::optional<std::tuple<std::string, std::uint64_t, std::uint32_t>> previous_preserved;
    for (const auto& storage : profile.callee_preserved_registers) {
        const auto current = std::tuple{storage.space.name(), storage.offset, storage.size};
        if (storage.space.empty() || storage.size == 0U ||
            storage.size > std::numeric_limits<std::uint64_t>::max() - storage.offset ||
            (previous_preserved && *previous_preserved >= current))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                            "An ABI profile's callee-preserved register ranges must be valid and uniquely ordered"));
        previous_preserved = current;
    }
    return {};
}

/// Resolves the Windows x64 register convention without depending on guessed register-space offsets.
/// @param resolve_register Active language resolver that returns exact storage for a named processor register.
/// @return A complete supported profile, no profile when any required register is absent, or an input diagnostic.
[[nodiscard]] inline Result<std::optional<AbiCallingConventionProfile>>
make_microsoft_x64_abi_profile(const AbiRegisterStorageResolver& resolve_register) {
    if (!resolve_register)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A Windows x64 ABI profile requires a named-register resolver"));

    AbiCallingConventionProfile profile;
    profile.id = "microsoft-x64.windows.v1";
    profile.compiler_spec_id = "windows";
    profile.shadow_space_bytes = 32U;
    profile.first_stack_argument_offset_from_entry_sp = 40U;
    profile.stack_argument_alignment = 8U;
    profile.variadic_float_register_mirror = true;

    constexpr std::array<std::string_view, 4U> integer_registers{"RCX", "RDX", "R8", "R9"};
    constexpr std::array<std::string_view, 4U> floating_registers{"XMM0_Qa", "XMM1_Qa", "XMM2_Qa", "XMM3_Qa"};
    /// Appends one resolved physical location while keeping an absent alias distinct from malformed storage.
    /// @param slots Destination collection for the candidate register alternative.
    /// @param ordinal Zero-based logical argument/return position represented by this register.
    /// @param value_class Physical value class selecting this register alternative.
    /// @param register_name Exact name requested from the active SLA register table.
    /// @return True when storage was resolved, false when the profile is unavailable, or a diagnostic on bad data.
    const auto append_slot = [&](std::vector<AbiRegisterSlot>& slots, std::uint32_t ordinal, AbiValueClass value_class,
                                 std::string_view register_name) -> Result<bool> {
        const auto storage = resolve_register(register_name);
        if (!storage)
            return false;
        if (storage->space.empty() || storage->size == 0U)
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "The active language resolved an ABI register to empty storage"));
        slots.push_back(AbiRegisterSlot{ordinal, value_class, *storage});
        return true;
    };

    for (std::uint32_t ordinal = 0U; ordinal < integer_registers.size(); ++ordinal) {
        const auto integer_added = append_slot(profile.argument_register_slots, ordinal,
                                               AbiValueClass::integer_or_pointer, integer_registers[ordinal]);
        if (!integer_added)
            return std::unexpected(integer_added.error());
        const auto floating_added = append_slot(profile.argument_register_slots, ordinal, AbiValueClass::floating_point,
                                                floating_registers[ordinal]);
        if (!floating_added)
            return std::unexpected(floating_added.error());
        // The default Windows x64 ABI passes 16-byte vector arguments indirectly; direct vector-register
        // argument positions belong to __vectorcall and must not leak into this ordinary fast-call profile.
        if (!*integer_added || !*floating_added)
            return std::optional<AbiCallingConventionProfile>{};
    }

    for (const auto& [value_class, register_name] : std::array<std::pair<AbiValueClass, std::string_view>, 3U>{
             std::pair{AbiValueClass::integer_or_pointer, std::string_view{"RAX"}},
             std::pair{AbiValueClass::floating_point, std::string_view{"XMM0_Qa"}},
             std::pair{AbiValueClass::vector, std::string_view{"XMM0"}}}) {
        const auto added = append_slot(profile.return_register_slots, 0U, value_class, register_name);
        if (!added)
            return std::unexpected(added.error());
        if (!*added)
            return std::optional<AbiCallingConventionProfile>{};
    }

    // Preserve the ABI's nonvolatile GP set as exact language-resolved bytes so dataflow can cross calls safely.
    constexpr std::array<std::string_view, 9U> preserved_registers{"RSP", "RBX", "RBP", "RSI", "RDI",
                                                                   "R12", "R13", "R14", "R15"};
    for (const auto register_name : preserved_registers) {
        const auto storage = resolve_register(register_name);
        if (!storage)
            return std::optional<AbiCallingConventionProfile>{};
        if (storage->space.empty() || storage->size == 0U)
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "A callee-preserved ABI register resolved to empty storage"));
        profile.callee_preserved_registers.push_back(*storage);
    }

    // Windows x64 preserves the low 128-bit XMM6-XMM15 state; upper YMM/ZMM extensions remain outside this profile.
    for (std::uint32_t ordinal = 6U; ordinal < 16U; ++ordinal) {
        const auto register_name = "XMM" + std::to_string(ordinal);
        const auto storage = resolve_register(register_name);
        if (!storage)
            return std::optional<AbiCallingConventionProfile>{};
        if (storage->space.empty() || storage->size != 16U)
            return std::unexpected(Error::make(
                DiagnosticCode::resource_mismatch,
                "A Windows x64 preserved XMM register must resolve to its complete 16-byte storage"));
        profile.callee_preserved_registers.push_back(*storage);
    }
    std::ranges::sort(profile.callee_preserved_registers, [](const auto& left, const auto& right) {
        return std::tie(left.space.name(), left.offset, left.size) <
               std::tie(right.space.name(), right.offset, right.size);
    });

    if (const auto valid = validate_abi_calling_convention_profile(profile); !valid)
        return std::unexpected(valid.error());
    return std::optional<AbiCallingConventionProfile>{std::move(profile)};
}

} // namespace recode::core
