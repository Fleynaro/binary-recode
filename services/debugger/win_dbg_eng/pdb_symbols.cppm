// Resolves native PDB source locations, frame scopes, and C++ expressions through a borrowed DbgEng symbol interface.
// The reader stays behind the WinDbgEng service boundary so source-provider details do not enlarge the live session's
// execution and lifecycle implementation; callers must invoke it only on the owning DbgEng engine thread.
module;

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <dbgeng.h>
#include <dbghelp.h>
#include <windows.h>
#endif

export module recode.service.debugger.win_dbg_eng.pdb_symbols;

import std;
import recode.core;

export namespace recode::services::debugger::win_dbg_eng {

namespace core = recode::core;
namespace model = recode::core::debugger;

/// Reads source records and scoped values from the DbgEng symbol provider for one stopped live target.
/// The symbol interface is borrowed from its owning session and is used only on that session's engine thread.
class PdbSymbolReader final {
public:
    /// Creates a reader bound to the session-owned symbol interface and target address space.
    /// @param native_symbols Non-owning IDebugSymbols3 pointer, or null until DbgEng initialization succeeds.
    /// @param address_space Address-space identity applied to all returned runtime addresses.
    explicit PdbSymbolReader(void* native_symbols = nullptr,
                             core::AddressSpaceId address_space = core::AddressSpaceId{"process"}) noexcept
        : native_symbols_{native_symbols}, address_space_{std::move(address_space)} {}

    /// Rebinds the borrowed interface after session initialization without transferring COM ownership.
    /// @param native_symbols Non-owning IDebugSymbols3 pointer retained by the owning session.
    /// @param address_space Address-space identity applied to all returned runtime addresses.
    void bind(void* native_symbols, core::AddressSpaceId address_space) noexcept {
        native_symbols_ = native_symbols;
        address_space_ = std::move(address_space);
    }

    /// Finds the loaded module that owns one instruction, including its exact path and symbol state.
    /// @param offset Runtime virtual address whose containing module is requested.
    /// @return The owning module, or no value when DbgEng cannot associate the address with a loaded image.
    [[nodiscard]] std::optional<model::Module> module_at(std::uint64_t offset) const {
#ifdef _WIN32
        auto* symbols = get_symbols();
        if (symbols == nullptr)
            return std::nullopt;
        ULONG index{};
        ULONG64 base{};
        if (FAILED(symbols->GetModuleByOffset(offset, 0U, &index, &base)))
            return std::nullopt;
        DEBUG_MODULE_PARAMETERS parameters{};
        ULONG64 requested_base = base;
        if (FAILED(symbols->GetModuleParameters(1U, &requested_base, 0U, &parameters)))
            return std::nullopt;
        std::array<char, 2'048U> image{};
        std::array<char, 2'048U> module_name{};
        std::array<char, 2'048U> loaded_image{};
        ULONG image_size{};
        ULONG module_size{};
        ULONG loaded_size{};
        if (FAILED(symbols->GetModuleNames(index, base, image.data(), static_cast<ULONG>(image.size()), &image_size,
                                           module_name.data(), static_cast<ULONG>(module_name.size()), &module_size,
                                           loaded_image.data(), static_cast<ULONG>(loaded_image.size()), &loaded_size)))
            return std::nullopt;
        const std::string name = module_name[0] != '\0' ? module_name.data() : image.data();
        const std::string path = loaded_image[0] != '\0' ? loaded_image.data() : image.data();
        const bool symbols_loaded =
            parameters.SymbolType != DEBUG_SYMTYPE_NONE && parameters.SymbolType != DEBUG_SYMTYPE_DEFERRED;
        return model::Module{name, path, core::Address{address_space_, base}, parameters.Size, symbols_loaded};
#else
        static_cast<void>(offset);
        return std::nullopt;
#endif
    }

    /// Resolves the PDB file and one-based line for an instruction address when debug line records are available.
    /// @param offset Runtime instruction address selected by the stack walker.
    /// @return PDB source coordinates, or no value for JIT, stripped, or otherwise unsymbolized code.
    [[nodiscard]] std::optional<model::NativeSourceLocation> source_at(std::uint64_t offset) const {
#ifdef _WIN32
        auto* symbols = get_symbols();
        if (symbols == nullptr)
            return std::nullopt;
        std::array<wchar_t, 32'768U> source_path{};
        ULONG source_line{};
        ULONG source_size{};
        ULONG64 source_displacement{};
        const HRESULT status =
            symbols->GetLineByOffsetWide(offset, &source_line, source_path.data(),
                                         static_cast<ULONG>(source_path.size()), &source_size, &source_displacement);
        if (status != S_OK || source_line == 0U)
            return std::nullopt;
        auto path = wide_to_utf8(source_path.data());
        if (!path || path->empty())
            return std::nullopt;
        return model::NativeSourceLocation{model::NativeSourceProvider::pdb, std::move(*path), source_line, 0U};
#else
        static_cast<void>(offset);
        return std::nullopt;
#endif
    }

    /// Resolves every instruction entry for one PDB source line and optional loaded-module identity.
    /// @param path UTF-8 source path recorded by CodeView/PDB.
    /// @param line One-based source line number.
    /// @param module_base Optional runtime module base used to disambiguate duplicate source paths.
    /// @return Bounded, deduplicated runtime entries; an empty vector keeps unresolved source breakpoints pending.
    [[nodiscard]] core::Result<std::vector<model::NativeSourceAddress>>
    resolve_source_line(std::string_view path, std::uint32_t line, std::optional<core::Address> module_base) const {
#ifndef _WIN32
        static_cast<void>(path);
        static_cast<void>(line);
        static_cast<void>(module_base);
        return std::unexpected(unsupported_platform());
#else
        if (path.empty() || line == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A native source path and one-based line are required"));
        auto* symbols = get_symbols();
        if (symbols == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "DbgEng native symbols are not initialized"));
        auto wide_path = utf8_to_wide(path, "native source path");
        if (!wide_path)
            return std::unexpected(wide_path.error());
        // CodeView records Windows separators even when a client supplies a forward-slash workspace path.
        std::ranges::replace(*wide_path, L'/', L'\\');
        ULONG available{};
        HRESULT status =
            symbols->GetSourceEntriesByLineWide(line, wide_path->c_str(), DEBUG_GSEL_DEFAULT, nullptr, 0U, &available);
        // An absent PDB or source file is a pending-breakpoint state, not a debugger transport failure.
        if ((FAILED(status) && available == 0U) || available == 0U)
            return std::vector<model::NativeSourceAddress>{};
        constexpr ULONG maximum_source_entries = 4'096U;
        const ULONG requested = std::min(available, maximum_source_entries);
        std::vector<DEBUG_SYMBOL_SOURCE_ENTRY> entries(requested);
        ULONG returned{};
        status = symbols->GetSourceEntriesByLineWide(line, wide_path->c_str(), DEBUG_GSEL_DEFAULT, entries.data(),
                                                     requested, &returned);
        if (FAILED(status))
            return std::unexpected(hresult_error("IDebugSymbols3::GetSourceEntriesByLineWide", status));
        std::vector<model::NativeSourceAddress> result;
        result.reserve(std::min(returned, requested));
        for (ULONG index = 0U; index < std::min(returned, requested); ++index) {
            const auto& entry = entries[index];
            if (module_base && entry.ModuleBase != module_base->offset)
                continue;
            const auto owner = module_at(entry.Offset);
            if (!owner || owner->base.offset != entry.ModuleBase)
                continue;
            result.push_back(
                model::NativeSourceAddress{core::Address{address_space_, entry.Offset}, owner->base, owner->path});
        }
        std::ranges::sort(result, {}, [](const model::NativeSourceAddress& item) {
            return std::pair{item.module_base.offset, item.instruction.offset};
        });
        result.erase(std::unique(result.begin(), result.end(),
                                 [](const auto& left, const auto& right) {
                                     return left.module_base == right.module_base &&
                                            left.instruction == right.instruction;
                                 }),
                     result.end());
        return result;
#endif
    }

    /// Reads locals, arguments, or direct children from a frame after its owning thread has been selected.
    /// @param frame_level Zero-based stack frame index previously returned by DbgEng.
    /// @param scope Selects local symbols, arguments, or direct child symbols.
    /// @param expression Parent expression required when enumerating children.
    /// @return Bounded portable variable records without retaining DbgEng symbol-group handles.
    [[nodiscard]] core::Result<std::vector<model::NativeVariable>>
    frame_variables(std::uint32_t frame_level, model::NativeVariableScope scope,
                    const std::optional<std::string>& expression) const {
#ifndef _WIN32
        static_cast<void>(frame_level);
        static_cast<void>(scope);
        static_cast<void>(expression);
        return std::unexpected(unsupported_platform());
#else
        auto* symbols = get_symbols();
        if (symbols == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "DbgEng native symbols are not initialized"));
        const HRESULT scope_status = symbols->SetScopeFrameByIndex(frame_level);
        if (FAILED(scope_status))
            return std::unexpected(hresult_error("IDebugSymbols3::SetScopeFrameByIndex", scope_status));
        NativeComPtr<IDebugSymbolGroup2> group;
        ULONG first_index{};
        ULONG end_index{};
        ULONG parent_index = DEBUG_ANY_ID;
        if (scope == model::NativeVariableScope::children) {
            if (!expression || expression->empty() || expression->size() > maximum_expression_bytes)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A child-variable request requires a non-empty expression of at most 8,192 bytes"));
            auto wide_expression = utf8_to_wide(*expression, "native expression");
            if (!wide_expression)
                return std::unexpected(wide_expression.error());
            HRESULT status = symbols->CreateSymbolGroup2(group.put());
            if (FAILED(status))
                return std::unexpected(hresult_error("IDebugSymbols3::CreateSymbolGroup2", status));
            status = group.get()->AddSymbolWide(wide_expression->c_str(), &parent_index);
            if (FAILED(status))
                return std::unexpected(hresult_error("IDebugSymbolGroup2::AddSymbolWide", status));
            status = group.get()->ExpandSymbol(parent_index, TRUE);
            if (FAILED(status))
                return std::vector<model::NativeVariable>{};
            status = group.get()->GetNumberSymbols(&end_index);
            if (FAILED(status))
                return std::unexpected(hresult_error("IDebugSymbolGroup2::GetNumberSymbols", status));
            first_index = parent_index + 1U;
        } else {
            const ULONG flags =
                scope == model::NativeVariableScope::arguments ? DEBUG_SCOPE_GROUP_ARGUMENTS : DEBUG_SCOPE_GROUP_LOCALS;
            const HRESULT status = symbols->GetScopeSymbolGroup2(flags, nullptr, group.put());
            if (FAILED(status))
                return std::unexpected(hresult_error("IDebugSymbols3::GetScopeSymbolGroup2", status));
            if (const HRESULT count_status = group.get()->GetNumberSymbols(&end_index); FAILED(count_status))
                return std::unexpected(hresult_error("IDebugSymbolGroup2::GetNumberSymbols", count_status));
        }
        constexpr ULONG maximum_scope_symbols = 512U;
        end_index = std::min(end_index, first_index + maximum_scope_symbols);
        std::vector<model::NativeVariable> result;
        result.reserve(end_index - first_index);
        for (ULONG index = first_index; index < end_index; ++index) {
            if (scope == model::NativeVariableScope::children) {
                DEBUG_SYMBOL_PARAMETERS parameters{};
                if (FAILED(group.get()->GetSymbolParameters(index, 1U, &parameters)) ||
                    parameters.ParentSymbol != parent_index)
                    continue;
            }
            std::array<wchar_t, 2'048U> wide_name{};
            ULONG name_size{};
            if (FAILED(group.get()->GetSymbolNameWide(index, wide_name.data(), static_cast<ULONG>(wide_name.size()),
                                                      &name_size)))
                continue;
            auto name = wide_to_utf8(wide_name.data()).value_or(std::string{});
            std::string child_expression;
            if (scope == model::NativeVariableScope::children) {
                child_expression = name.starts_with(*expression) ? name
                                   : name.starts_with("[")       ? *expression + name
                                                                 : *expression + "." + name;
            } else {
                child_expression = name;
            }
            auto variable = variable_from_group(group.get(), index, std::move(child_expression));
            if (variable)
                result.push_back(std::move(*variable));
        }
        return result;
#endif
    }

    /// Evaluates a C++ expression in a selected frame using a short-lived DbgEng symbol group.
    /// @param frame_level Zero-based stack frame index previously returned by DbgEng.
    /// @param expression C++ expression evaluated against the selected native PDB scope.
    /// @return Type, display value, expandable child count, and optional storage address.
    [[nodiscard]] core::Result<model::NativeVariable> evaluate_expression(std::uint32_t frame_level,
                                                                          std::string_view expression) const {
#ifndef _WIN32
        static_cast<void>(frame_level);
        static_cast<void>(expression);
        return std::unexpected(unsupported_platform());
#else
        if (expression.empty() || expression.size() > maximum_expression_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Native expressions must contain 1 to 8,192 UTF-8 bytes"));
        auto* symbols = get_symbols();
        if (symbols == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "DbgEng native symbols are not initialized"));
        const HRESULT scope_status = symbols->SetScopeFrameByIndex(frame_level);
        if (FAILED(scope_status))
            return std::unexpected(hresult_error("IDebugSymbols3::SetScopeFrameByIndex", scope_status));
        auto wide_expression = utf8_to_wide(expression, "native expression");
        if (!wide_expression)
            return std::unexpected(wide_expression.error());
        NativeComPtr<IDebugSymbolGroup2> group;
        HRESULT status = symbols->CreateSymbolGroup2(group.put());
        if (FAILED(status))
            return std::unexpected(hresult_error("IDebugSymbols3::CreateSymbolGroup2", status));
        ULONG index = DEBUG_ANY_ID;
        status = group.get()->AddSymbolWide(wide_expression->c_str(), &index);
        if (FAILED(status))
            return std::unexpected(hresult_error("IDebugSymbolGroup2::AddSymbolWide", status));
        return variable_from_group(group.get(), index, std::string{expression});
#endif
    }

private:
    /// Owns one temporary COM interface returned by DbgEng while keeping its lifetime scoped to one query.
    template <typename Interface> class NativeComPtr final {
    public:
        /// Releases the temporary COM reference when the owning PDB query finishes.
        ~NativeComPtr() {
#ifdef _WIN32
            if (value_ != nullptr)
                value_->Release();
#endif
        }

        /// Provides an output slot for a DbgEng interface query and clears a previous reference first.
        /// @return Writable interface pointer storage owned by this guard.
        [[nodiscard]] Interface** put() noexcept {
#ifdef _WIN32
            if (value_ != nullptr) {
                value_->Release();
                value_ = nullptr;
            }
#endif
            return &value_;
        }

        /// Returns the non-owning interface pointer used for one DbgEng query.
        /// @return The stored interface pointer, or null before a successful query.
        [[nodiscard]] Interface* get() const noexcept {
            return value_;
        }

        /// Prevents duplicating an owned COM reference.
        NativeComPtr(const NativeComPtr&) = delete;

        /// Prevents copying an owned COM reference.
        NativeComPtr& operator=(const NativeComPtr&) = delete;

        /// Creates an empty holder for one upcoming DbgEng interface result.
        NativeComPtr() = default;

    private:
        /// Sole COM reference acquired by the owning DbgEng query.
        Interface* value_{};
    };

    /// Returns the locally defined error used when a non-Windows build requests native symbols.
    /// @return A platform diagnostic that does not expose Windows types through the public module interface.
    [[nodiscard]] static core::Error unsupported_platform() {
        return core::Error::make(core::DiagnosticCode::unsupported,
                                 "Native PDB symbols are available only through the Windows DbgEng provider.",
                                 "Use the live Windows debugger session for native PDB operations.");
    }

#ifdef _WIN32
    /// Converts a DbgEng HRESULT into a portable error without embedding target data or source contents.
    /// @param operation Native DbgEng API name associated with the failure.
    /// @param result HRESULT returned by that API.
    /// @return Resource diagnostic with the native status code and debugger remediation guidance.
    [[nodiscard]] static core::Error hresult_error(std::string_view operation, HRESULT result) {
        std::ostringstream text;
        text << "HRESULT 0x" << std::hex << static_cast<unsigned long>(result);
        return core::Error::make(core::DiagnosticCode::resource_unavailable,
                                 "WinDbgEng " + std::string{operation} + " failed: " + text.str(),
                                 "Verify that the target is stopped and its PDB is loaded.");
    }

    /// Converts a validated UTF-8 expression or source path to the UTF-16 representation required by DbgEng.
    /// @param value UTF-8 text supplied by the debugger contract.
    /// @param field Name used in safe invalid-argument diagnostics.
    /// @return UTF-16 text or an input-validation error.
    [[nodiscard]] static core::Result<std::wstring> utf8_to_wide(std::string_view value, std::string_view field) {
        if (value.find('\0') != std::string_view::npos)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                  "Native debugger " + std::string{field} + " contains a null byte"));
        if (value.empty())
            return std::wstring{};
        const int required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                                                 static_cast<int>(value.size()), nullptr, 0);
        if (required <= 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Native debugger " + std::string{field} + " is not valid UTF-8"));
        std::wstring converted(static_cast<std::size_t>(required), L'\0');
        if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()),
                                converted.data(), required) != required)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                  "Native debugger " + std::string{field} + " could not be converted"));
        return converted;
    }

    /// Converts one null-terminated DbgEng UTF-16 value into a portable UTF-8 string.
    /// @param value Null-terminated native string returned by DbgEng.
    /// @return UTF-8 text, or an encoding error when the native value is malformed.
    [[nodiscard]] static core::Result<std::string> wide_to_utf8(const wchar_t* value) {
        if (value == nullptr || *value == L'\0')
            return std::string{};
        const int length = static_cast<int>(std::wcslen(value));
        const int required =
            WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value, length, nullptr, 0, nullptr, nullptr);
        if (required <= 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "DbgEng returned text that cannot be converted to UTF-8"));
        std::string converted(static_cast<std::size_t>(required), '\0');
        if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value, length, converted.data(), required, nullptr,
                                nullptr) != required)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "DbgEng returned text that could not be converted to UTF-8"));
        return converted;
    }

    /// Returns the borrowed IDebugSymbols3 interface while keeping Windows ABI types private to this module.
    /// @return The current session-owned symbol interface, or null before native initialization.
    [[nodiscard]] IDebugSymbols3* get_symbols() const noexcept {
        return static_cast<IDebugSymbols3*>(native_symbols_);
    }

    /// Reads one symbol group's name, type, display value, children count, and optional address.
    /// @param group Symbol group bound to the selected native stack frame.
    /// @param index Zero-based symbol group index to read.
    /// @param expression Expression that DbgEng can reevaluate in the same frame.
    /// @return Portable variable data, marking values unavailable in the current state explicitly.
    [[nodiscard]] core::Result<model::NativeVariable> variable_from_group(IDebugSymbolGroup2* group, ULONG index,
                                                                          std::string expression) const {
        std::array<wchar_t, 2'048U> wide_name{};
        std::array<wchar_t, 2'048U> wide_type{};
        std::array<wchar_t, 8'192U> wide_value{};
        ULONG name_size{};
        ULONG type_size{};
        ULONG value_size{};
        if (const HRESULT status =
                group->GetSymbolNameWide(index, wide_name.data(), static_cast<ULONG>(wide_name.size()), &name_size);
            FAILED(status))
            return std::unexpected(hresult_error("IDebugSymbolGroup2::GetSymbolNameWide", status));
        const HRESULT type_status =
            group->GetSymbolTypeNameWide(index, wide_type.data(), static_cast<ULONG>(wide_type.size()), &type_size);
        const HRESULT value_status =
            group->GetSymbolValueTextWide(index, wide_value.data(), static_cast<ULONG>(wide_value.size()), &value_size);
        const auto name = wide_to_utf8(wide_name.data()).value_or(std::string{});
        const auto type =
            SUCCEEDED(type_status) ? wide_to_utf8(wide_type.data()).value_or(std::string{}) : std::string{};
        const auto value = SUCCEEDED(value_status) ? wide_to_utf8(wide_value.data()).value_or(std::string{})
                                                   : std::string{"<value unavailable in this frame>"};
        DEBUG_SYMBOL_PARAMETERS parameters{};
        std::uint32_t child_count{};
        if (SUCCEEDED(group->GetSymbolParameters(index, 1U, &parameters)))
            child_count = std::min<std::uint32_t>(parameters.SubElements, 1'024U);
        ULONG64 offset{};
        std::optional<core::Address> address;
        if (SUCCEEDED(group->GetSymbolOffset(index, &offset)))
            address = core::Address{address_space_, offset};
        return model::NativeVariable{name, type, value, std::move(expression), child_count, address};
    }
#endif

    /// Maximum expression bytes accepted by frame inspection and child expansion.
    static constexpr std::size_t maximum_expression_bytes = 8'192U;
    /// Non-owning IDebugSymbols3 interface whose lifetime is managed by the session.
    void* native_symbols_{};
    /// Target address-space identity applied to source addresses and symbol storage locations.
    core::AddressSpaceId address_space_;
};

} // namespace recode::services::debugger::win_dbg_eng
