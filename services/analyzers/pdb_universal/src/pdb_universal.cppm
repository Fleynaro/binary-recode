// Module purpose: This module reads Microsoft PDB MSF/CodeView metadata and applies named types, field layouts,
// typedefs, procedure prototypes, symbols, and explicit procedure attributes after proving that the PDB identity
// matches a PE CodeView record. It also retains the indexed TPI graph so project promotion can resolve nested pointer,
// array, alias, bit-field, and function types without reparsing or guessing from display strings.
export module analyzer_pdb_universal;

import analyzer;
import pe_loader;
import recode.observability.telemetry;
import std;

// The checked raw-file boundary follows Ghidra's PdbParser, PdbNewDebugInfo, and SymbolRecords, while application
// follows PdbUniversalAnalyzer and DefaultPdbApplicator within the native name and explicit-procedure-flag contract.

export namespace recode::pdb::universal {

/// Reports a malformed or unsupported raw PDB input without exposing parser state.
struct PdbError {
    std::string message;
};

/// Carries the PDB identity stream used to match a CodeView reference.
struct PdbIdentity {
    std::uint32_t version{};
    std::uint32_t signature{};
    std::uint32_t age{};
    std::array<std::uint8_t, 16> guid{};

    /// Formats the CodeView GUID using the Windows textual byte ordering.
    [[nodiscard]] std::string guid_string() const;
};

/// Requires a parsed PDB identity to exactly match one supported CodeView reference owned by the loaded PE image.
/// @param identity PDB information-stream identity containing its age and GUID or signature.
/// @param debug_entries Immutable debug-directory rows parsed from the same PE image used by the analyzer.
/// @return Success when any valid RSDS GUID/age or NB10 signature/age pair matches; otherwise a bounded diagnostic.
[[nodiscard]] std::expected<void, PdbError>
validate_pe_code_view_identity(const PdbIdentity& identity, std::span<const pe::DebugDirectoryEntry> debug_entries);

/// Represents one supported CodeView symbol record after MSF translation, including explicit procedure attributes.
struct PdbSymbol {
    /// Original CodeView spelling used to retain imported symbol identity.
    std::string name;
    /// Supported CodeView record category such as procedure, data, or public.
    std::string kind;
    /// One-based PE section number from the CodeView segment field.
    std::uint16_t section{};
    /// Section-relative byte offset recorded by CodeView.
    std::uint32_t offset{};
    /// Procedure or data extent reported by the CodeView record, when present.
    std::uint32_t size{};
    /// Type index used to resolve bounded procedure ABI metadata.
    std::uint32_t type_index{};
    /// True when the record describes a procedure rather than a data/public symbol.
    bool function{};
    /// True when the procedure carries `CV_PROCFLAGS.IsNoReturn`; always false for non-procedure records.
    bool no_return{};
    /// True when the record is global rather than local to one module.
    bool global{};
};

/// Represents one named aggregate or enumeration declaration with a readable field summary.
struct PdbType {
    /// Fully qualified CodeView name retained as one stable spelling for legacy consumers.
    std::string name;
    /// CodeView TPI index of this declaration.
    std::uint32_t index{};
    /// Aggregate category, such as struct, class, union, or enum.
    std::string kind;
    /// Declared storage size in bytes.
    std::uint32_t size{};
    /// Human-readable field and enumerator summaries retained for parser clients.
    std::vector<std::pair<std::string, std::string>> fields;
};

/// Describes one CodeView LF_MFUNCTION signature without assigning target-machine storage.
struct PdbMemberFunctionSignature {
    /// CodeView type index of the owning class or structure.
    std::uint32_t class_type_index{};
    /// Readable owner type spelling used to associate the member with its containing class.
    std::string class_type;
    /// CodeView type index of the method's return value.
    std::uint32_t return_type_index{};
    /// Readable return type spelling, including pointer and qualifier syntax where supported.
    std::string return_type;
    /// Readable hidden receiver spelling from the LF_MFUNCTION this-pointer type index.
    std::string this_type;
    /// True when LF_MFUNCTION contains a receiver type; false identifies a static member function.
    bool has_this_pointer{};
    /// Ordered explicit parameter spellings; the LF_MFUNCTION record identifies the hidden receiver separately.
    std::vector<std::string> parameter_types;
    /// CodeView calling-convention spelling; Win64 callers still use the unified x64 register ABI.
    std::string calling_convention;
    /// Whether the final argument-list entry uses CodeView's variadic sentinel.
    bool variadic{};
    /// Whether CodeView marks this member as an instance constructor, including virtual-base constructors.
    bool constructor{};
    /// Whether this-pointer adjustment is nonzero and therefore needs thunk-specific treatment.
    bool has_this_adjustment{};
};

/// Describes one CodeView LF_PROCEDURE signature without assigning target-machine storage.
struct PdbProcedureAbiSignature {
    /// CodeView type index of the procedure's return value.
    std::uint32_t return_type_index{};
    /// Readable return type spelling, including pointer syntax where supported.
    std::string return_type;
    /// Ordered explicit parameter spellings from LF_ARGLIST; the variadic sentinel is not included.
    std::vector<std::string> parameter_types;
    /// CodeView source calling convention; Win64 callers use the unified x64 register ABI.
    std::string calling_convention;
    /// Whether the final argument-list entry uses CodeView's variadic sentinel.
    bool variadic{};
};

/// Owns the immutable metadata collected from one PDB parse for analyzer and ABI consumers.
struct PdbFile {
    /// Identity stream copied from the PDB so consumers can validate its PE CodeView reference.
    PdbIdentity identity;
    /// Named aggregate, enumeration, and alias declarations decoded from the TPI stream.
    std::vector<PdbType> types;
    /// Indexed CodeView TPI nodes, including anonymous wrappers referenced by declarations and prototypes.
    std::vector<recode::analyzer::PdbTypeRecord> type_records;
    /// Function and data symbols whose section/offset coordinates belong to the original image.
    std::vector<PdbSymbol> symbols;
    /// Legacy return/parameter spellings keyed by ordinary procedure type index.
    std::map<std::uint32_t, std::pair<std::string, std::vector<std::string>>> procedure_signatures;
    /// ABI evidence for ordinary LF_PROCEDURE records keyed by the symbol's CodeView type index.
    std::map<std::uint32_t, PdbProcedureAbiSignature> procedure_abi_signatures;
    /// ABI evidence for LF_MFUNCTION records, including hidden receiver and adjustment state.
    std::map<std::uint32_t, PdbMemberFunctionSignature> member_function_signatures;
    /// Readable type spellings keyed by CodeView TPI index for this parsed file's lifetime.
    std::map<std::uint32_t, std::string> type_names;

    /// Returns the stable source-level type spelling for a CodeView type index.
    /// @param type_index Type index whose stable spelling is requested.
    /// @return Primitive or named source spelling, or `undefined` when the parsed PDB has no known name.
    [[nodiscard]] std::string type_name(std::uint32_t type_index) const;

    /// Returns the source-level return and parameter spellings for a procedure type.
    /// @param type_index CodeView procedure type index stored by the referenced function symbol.
    /// @return Legacy source-level signature, or no value when this parsed PDB has no signature for the index.
    [[nodiscard]] std::optional<std::pair<std::string, std::vector<std::string>>>
    procedure_signature(std::uint32_t type_index) const;

    /// Returns explicit parameter and return spellings plus calling-convention evidence for an LF_PROCEDURE.
    /// @param type_index Type index stored on one procedure symbol.
    /// @return The procedure ABI evidence, or no value when the record is not a supported LF_PROCEDURE.
    [[nodiscard]] std::optional<PdbProcedureAbiSignature>
    procedure_abi_signature(std::uint32_t type_index) const;

    /// Returns explicit parameters, return spelling, and hidden-receiver evidence for one LF_MFUNCTION.
    /// @param type_index CodeView member-function type index stored on a member symbol.
    /// @return The member ABI evidence, or no value when the record is not a supported LF_MFUNCTION.
    [[nodiscard]] std::optional<PdbMemberFunctionSignature>
    member_function_signature(std::uint32_t type_index) const;
};

/// Reads Microsoft PDB 7.0 MSF containers, TPI records, and CodeView symbols.
class PdbReader final {
public:
    /// Reads a complete raw PDB file and rejects truncated or unsupported streams.
    /// @param path Filesystem path to one Microsoft PDB 7.0 container.
    /// @return Parsed immutable metadata, or a diagnostic explaining why the file could not be read safely.
    [[nodiscard]] static std::expected<PdbFile, PdbError> parse(const std::filesystem::path& path);
};

} // namespace recode::pdb::universal

export namespace recode::analyzer {

/// Imports supported raw PDB types, procedure prototypes, function/global names, and explicit no-return attributes.
class PdbUniversalAnalyzer final : public Analyzer {
public:
    /// Returns the PDB Universal priority and whole-image trigger contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Parses the configured raw PDB and applies identity-matched type, symbol, and prototype records to context.
    /// @param context Mutable PE analysis state carrying the loaded image's CodeView identity and output model.
    /// @param events Trigger events; PDB symbol application inspects the current image rather than one event subset.
    /// @param cancellation Cooperative stop request checked before parsing and while applying symbols.
    /// @return None; successful matching records update context, while parse, identity, and apply failures are reported.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override;
};

} // namespace recode::analyzer

namespace recode::pdb::universal {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Reads little-endian integers from a bounded byte span.
class ByteReader final {
public:
    /// Creates a reader over one complete stream or record payload.
    explicit ByteReader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    /// Returns the current cursor position.
    [[nodiscard]] std::size_t position() const noexcept {
        return position_;
    }

    /// Returns the remaining byte count.
    [[nodiscard]] std::size_t remaining() const noexcept {
        return bytes_.size() - position_;
    }

    /// Moves the cursor to an absolute bounded position.
    [[nodiscard]] bool seek(std::size_t position) noexcept {
        if (position > bytes_.size())
            return false;
        position_ = position;
        return true;
    }

    /// Reads one unsigned byte.
    [[nodiscard]] std::optional<std::uint8_t> u8() noexcept {
        if (remaining() < 1U)
            return std::nullopt;
        return bytes_[position_++];
    }

    /// Reads one little-endian unsigned 16-bit value.
    [[nodiscard]] std::optional<std::uint16_t> u16() noexcept {
        if (remaining() < 2U)
            return std::nullopt;
        const auto value =
            static_cast<std::uint16_t>(bytes_[position_]) | (static_cast<std::uint16_t>(bytes_[position_ + 1U]) << 8U);
        position_ += 2U;
        return value;
    }

    /// Reads one little-endian unsigned 32-bit value.
    [[nodiscard]] std::optional<std::uint32_t> u32() noexcept {
        if (remaining() < 4U)
            return std::nullopt;
        const auto value = static_cast<std::uint32_t>(bytes_[position_]) |
                           (static_cast<std::uint32_t>(bytes_[position_ + 1U]) << 8U) |
                           (static_cast<std::uint32_t>(bytes_[position_ + 2U]) << 16U) |
                           (static_cast<std::uint32_t>(bytes_[position_ + 3U]) << 24U);
        position_ += 4U;
        return value;
    }

    /// Reads one little-endian signed 32-bit value.
    [[nodiscard]] std::optional<std::int32_t> i32() noexcept {
        const auto value = u32();
        return value ? std::optional{std::bit_cast<std::int32_t>(*value)} : std::nullopt;
    }

    /// Reads a bounded byte span and advances the cursor.
    [[nodiscard]] std::optional<std::span<const std::uint8_t>> bytes(std::size_t count) noexcept {
        if (count > remaining())
            return std::nullopt;
        const auto result = bytes_.subspan(position_, count);
        position_ += count;
        return result;
    }

    /// Reads a nul-terminated UTF-8/ANSI string from the current cursor.
    [[nodiscard]] std::optional<std::string> string() {
        const auto begin = position_;
        while (position_ < bytes_.size() && bytes_[position_] != 0U)
            ++position_;
        if (position_ == bytes_.size())
            return std::nullopt;
        std::string result(reinterpret_cast<const char*>(bytes_.data() + begin), position_ - begin);
        ++position_;
        return result;
    }

private:
    std::span<const std::uint8_t> bytes_;
    std::size_t position_{};
};

/// Returns a parser error with a consistent source-specific prefix.
[[nodiscard]] PdbError error(std::string message) {
    return PdbError{"PDB Universal: " + std::move(message)};
}

/// Reads an entire file without silently accepting partial reads.
[[nodiscard]] std::expected<std::vector<std::uint8_t>, PdbError> read_file(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input)
        return std::unexpected(error("cannot open '" + path.string() + "'"));
    const auto end = input.tellg();
    if (end < 0)
        return std::unexpected(error("cannot determine the size of '" + path.string() + "'"));
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(end));
    input.seekg(0, std::ios::beg);
    if (!bytes.empty() &&
        !input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size())))
        return std::unexpected(error("cannot read '" + path.string() + "' completely"));
    return bytes;
}

/// Represents a validated MSF stream directory and its raw streams.
class MsfFile final {
public:
    /// Parses the PDB 7.0 superblock and directory into independent stream bytes.
    [[nodiscard]] static std::expected<MsfFile, PdbError> parse(std::vector<std::uint8_t> bytes) {
        static constexpr std::string_view signature = "Microsoft C/C++ MSF 7.00\r\n\x1a"
                                                      "DS\0\0\0";
        if (bytes.size() < 56U || !std::equal(signature.begin(), signature.end(), bytes.begin()))
            return std::unexpected(error("input is not a Microsoft PDB 7.0 MSF file"));
        ByteReader header(std::span<const std::uint8_t>(bytes).subspan(32));
        const auto block_size = header.u32();
        const auto free_map = header.u32();
        const auto block_count = header.u32();
        const auto directory_bytes = header.u32();
        const auto reserved = header.u32();
        const auto directory_map = header.u32();
        static_cast<void>(free_map);
        static_cast<void>(reserved);
        if (!block_size || !block_count || !directory_bytes || !directory_map || *block_size < 512U ||
            (*block_size & (*block_size - 1U)) != 0U || *block_count == 0U)
            return std::unexpected(error("MSF superblock has invalid sizing fields"));
        const std::uint64_t image_size = static_cast<std::uint64_t>(*block_size) * *block_count;
        if (image_size > bytes.size())
            return std::unexpected(error("MSF block count exceeds the file"));
        const std::size_t directory_page_count =
            (static_cast<std::size_t>(*directory_bytes) + *block_size - 1U) / *block_size;
        const std::size_t map_offset = static_cast<std::size_t>(*directory_map) * *block_size;
        if (directory_page_count > bytes.size() / 4U || map_offset > bytes.size() ||
            directory_page_count * 4U > bytes.size() - map_offset)
            return std::unexpected(error("MSF directory page map is truncated"));
        std::vector<std::uint32_t> directory_pages;
        ByteReader page_map(std::span<const std::uint8_t>(bytes).subspan(map_offset));
        for (std::size_t index = 0; index < directory_page_count; ++index) {
            const auto page = page_map.u32();
            if (!page || *page >= *block_count)
                return std::unexpected(error("MSF directory contains an invalid page number"));
            directory_pages.push_back(*page);
        }
        std::vector<std::uint8_t> directory;
        directory.reserve(*directory_bytes);
        for (const auto page : directory_pages) {
            const auto offset = static_cast<std::size_t>(page) * *block_size;
            const auto count = std::min<std::size_t>(*block_size, *directory_bytes - directory.size());
            if (offset > bytes.size() || count > bytes.size() - offset)
                return std::unexpected(error("MSF directory page is outside the file"));
            directory.insert(directory.end(), bytes.begin() + static_cast<std::ptrdiff_t>(offset),
                             bytes.begin() + static_cast<std::ptrdiff_t>(offset + count));
            if (directory.size() == *directory_bytes)
                break;
        }
        ByteReader directory_reader(directory);
        const auto stream_count = directory_reader.u32();
        if (!stream_count || *stream_count > 0x100000U)
            return std::unexpected(error("MSF stream count is invalid"));
        std::vector<std::uint32_t> stream_sizes;
        stream_sizes.reserve(*stream_count);
        for (std::uint32_t index = 0; index < *stream_count; ++index) {
            const auto size = directory_reader.u32();
            if (!size)
                return std::unexpected(error("MSF stream size table is truncated"));
            stream_sizes.push_back(*size);
        }
        MsfFile result;
        result.streams_.resize(*stream_count);
        for (std::size_t stream_index = 0; stream_index < stream_sizes.size(); ++stream_index) {
            const auto size = stream_sizes[stream_index];
            if (size == 0xffffffffU)
                continue;
            const std::size_t page_count = (static_cast<std::size_t>(size) + *block_size - 1U) / *block_size;
            std::vector<std::uint32_t> pages;
            pages.reserve(page_count);
            for (std::size_t page = 0; page < page_count; ++page) {
                const auto page_number = directory_reader.u32();
                if (!page_number || *page_number >= *block_count)
                    return std::unexpected(error("MSF stream page table is truncated or invalid"));
                pages.push_back(*page_number);
            }
            auto& stream = result.streams_[stream_index];
            stream.reserve(size);
            for (const auto page : pages) {
                const auto offset = static_cast<std::size_t>(page) * *block_size;
                const auto count = std::min<std::size_t>(*block_size, static_cast<std::size_t>(size) - stream.size());
                if (offset > bytes.size() || count > bytes.size() - offset)
                    return std::unexpected(error("MSF stream page is outside the file"));
                stream.insert(stream.end(), bytes.begin() + static_cast<std::ptrdiff_t>(offset),
                              bytes.begin() + static_cast<std::ptrdiff_t>(offset + count));
                if (stream.size() == size)
                    break;
            }
            if (stream.size() != size)
                return std::unexpected(error("MSF stream is shorter than its directory size"));
        }
        result.block_size_ = *block_size;
        return result;
    }

    /// Returns one parsed stream, or an empty stream for a nil index.
    [[nodiscard]] const std::vector<std::uint8_t>* stream(std::size_t index) const noexcept {
        return index < streams_.size() ? &streams_[index] : nullptr;
    }

private:
    std::uint32_t block_size_{};
    std::vector<std::vector<std::uint8_t>> streams_;
};

/// Describes one internal type record while retaining its original leaf bytes.
struct TypeNode {
    std::uint16_t leaf{};
    std::vector<std::uint8_t> payload;
};

/// Reads a CodeView numeric leaf and returns its value and new cursor.
[[nodiscard]] std::optional<std::pair<std::int64_t, std::size_t>> numeric_leaf(std::span<const std::uint8_t> bytes,
                                                                               std::size_t position) {
    if (position + 2U > bytes.size())
        return std::nullopt;
    ByteReader reader(bytes.subspan(position));
    const auto marker = reader.u16();
    if (!marker)
        return std::nullopt;
    if (*marker < 0x8000U)
        return std::pair{static_cast<std::int64_t>(*marker), position + 2U};
    const auto read_signed = [&](auto value) -> std::optional<std::pair<std::int64_t, std::size_t>> {
        return value ? std::optional{std::pair{static_cast<std::int64_t>(*value), position + reader.position()}}
                     : std::nullopt;
    };
    switch (*marker) {
        case 0x8000U: {
            const auto value = reader.u8();
            return value ? std::optional{std::pair{static_cast<std::int64_t>(std::bit_cast<std::int8_t>(*value)),
                                                   position + reader.position()}}
                         : std::nullopt;
        }
        case 0x8001U: {
            const auto value = reader.u16();
            return value ? std::optional{std::pair{static_cast<std::int64_t>(std::bit_cast<std::int16_t>(*value)),
                                                   position + reader.position()}}
                         : std::nullopt;
        }
        case 0x8002U: {
            const auto value = reader.u16();
            return value ? std::optional{std::pair{static_cast<std::int64_t>(*value), position + reader.position()}}
                         : std::nullopt;
        }
        case 0x8003U: {
            const auto value = reader.u32();
            return value ? std::optional{std::pair{static_cast<std::int64_t>(std::bit_cast<std::int32_t>(*value)),
                                                   position + reader.position()}}
                         : std::nullopt;
        }
        case 0x8004U: {
            const auto value = reader.u32();
            return value ? std::optional{std::pair{static_cast<std::int64_t>(*value), position + reader.position()}}
                         : std::nullopt;
        }
        case 0x8009U: {
            const auto low = reader.u32();
            const auto high = reader.u32();
            if (!low || !high)
                return std::nullopt;
            return std::pair{static_cast<std::int64_t>(static_cast<std::uint64_t>(*low) |
                                                       (static_cast<std::uint64_t>(*high) << 32U)),
                             position + reader.position()};
        }
        case 0x800aU: {
            const auto low = reader.u32();
            const auto high = reader.u32();
            if (!low || !high)
                return std::nullopt;
            return std::pair{static_cast<std::int64_t>(static_cast<std::uint64_t>(*low) |
                                                       (static_cast<std::uint64_t>(*high) << 32U)),
                             position + reader.position()};
        }
        default:
            return std::nullopt;
    }
}

/// Resolves the direct and pointer-encoded primitive CodeView type indices emitted by MSVC.
/// @param index Compact CodeView type index with the simple kind in its low byte and pointer mode in bits 8–10.
/// @return Source spelling for a supported simple type, or empty for an indexed TPI node, unknown kind, or mode.
[[nodiscard]] std::string primitive_type_name(std::uint32_t index) {
    constexpr std::uint32_t simple_kind_mask = 0x00FFU;
    constexpr std::uint32_t simple_mode_mask = 0x0700U;
    if (index >= 0x1000U)
        return {};
    const auto kind = index & simple_kind_mask;
    const auto mode = index & simple_mode_mask;
    std::string name;
    switch (kind) {
        case 0x0003U:
            name = "void";
            break;
        case 0x0007U:
            name = "unknown";
            break;
        case 0x0008U:
            name = "HRESULT";
            break;
        case 0x0010U:
            name = "signed char";
            break;
        case 0x0020U:
            name = "unsigned char";
            break;
        case 0x0068U:
            name = "__int8";
            break;
        case 0x0069U:
            name = "unsigned __int8";
            break;
        case 0x0070U:
            name = "char";
            break;
        case 0x0071U:
            name = "wchar_t";
            break;
        case 0x007AU:
            name = "char16_t";
            break;
        case 0x007BU:
            name = "char32_t";
            break;
        case 0x007CU:
            name = "char8_t";
            break;
        case 0x0011U:
            name = "short";
            break;
        case 0x0021U:
            name = "unsigned short";
            break;
        case 0x0072U:
            name = "short";
            break;
        case 0x0073U:
            name = "unsigned short";
            break;
        case 0x0012U:
            name = "long";
            break;
        case 0x0022U:
            name = "unsigned long";
            break;
        case 0x0074U:
            name = "int";
            break;
        case 0x0075U:
            name = "unsigned int";
            break;
        case 0x0013U:
            name = "__int64";
            break;
        case 0x0023U:
            name = "unsigned __int64";
            break;
        case 0x0076U:
            name = "__int64";
            break;
        case 0x0077U:
            name = "unsigned __int64";
            break;
        case 0x0030U:
            name = "bool";
            break;
        case 0x0040U:
            name = "float";
            break;
        case 0x0041U:
            name = "double";
            break;
        default:
            return {};
    }

    if (mode == 0U)
        return name;
    if (mode != 0x0100U && mode != 0x0200U && mode != 0x0300U && mode != 0x0400U && mode != 0x0500U &&
        mode != 0x0600U && mode != 0x0700U)
        return {};
    // LLVM's TypeIndex stores the simple primitive kind and its pointer mode in separate bit fields.
    return name == "void" ? "void *" : name + "*";
}

/// Provides safe cursor access to a type-node payload.
[[nodiscard]] std::span<const std::uint8_t> payload(const TypeNode& node) {
    return node.payload;
}

/// Parses a type stream and returns its indexed records.
[[nodiscard]] std::expected<std::map<std::uint32_t, TypeNode>, PdbError>
parse_types(const std::vector<std::uint8_t>& stream) {
    if (stream.size() < 20U)
        return std::unexpected(error("TPI stream is truncated"));
    ByteReader header(stream);
    const auto version = header.u32();
    const auto header_size = header.u32();
    const auto first_index = header.u32();
    const auto last_index = header.u32();
    const auto record_bytes = header.u32();
    if (!version || !header_size || !first_index || !last_index || !record_bytes || *header_size < 20U ||
        *header_size > stream.size() || *last_index < *first_index ||
        static_cast<std::uint64_t>(*header_size) + *record_bytes > stream.size())
        return std::unexpected(error("TPI header is invalid"));
    ByteReader records(std::span<const std::uint8_t>(stream).subspan(*header_size, *record_bytes));
    std::map<std::uint32_t, TypeNode> result;
    std::uint32_t index = *first_index;
    while (records.remaining() > 0U && index < *last_index) {
        const auto length = records.u16();
        if (!length || *length < 2U || *length - 2U > records.remaining())
            return std::unexpected(error("TPI record length is invalid"));
        const auto leaf = records.u16();
        if (!leaf)
            return std::unexpected(error("TPI record leaf is truncated"));
        const auto record = records.bytes(*length - 2U);
        if (!record)
            return std::unexpected(error("TPI record payload is truncated"));
        result.emplace(index++, TypeNode{*leaf, std::vector<std::uint8_t>(record->begin(), record->end())});
    }
    if (index != *last_index)
        return std::unexpected(error("TPI record count does not match the header"));
    return result;
}

/// Resolves a CodeView type index into a readable spelling with cycle protection.
[[nodiscard]] std::string describe_type(const std::map<std::uint32_t, TypeNode>& types, std::uint32_t index,
                                        std::set<std::uint32_t>& visiting);

/// Collects the structured members and enumerators represented by an LF_FIELDLIST chain.
struct ParsedFieldList final {
    /// Ordered instance, base, and static member records with their original CodeView type identities.
    std::vector<recode::analyzer::PdbTypeFieldRecord> fields;
    /// Ordered enumeration values decoded from LF_ENUMERATE records.
    std::vector<recode::analyzer::PdbTypeEnumValueRecord> enum_values;
};

/// Parses members, enumerators, base classes, and continuation records from LF_FIELDLIST records.
/// @param types Complete TPI node table used to resolve bit-field wrappers.
/// @param field_index Starting field-list type index.
/// @param visiting Active continuation indices used to reject malformed cycles.
/// @return Structured field and enumerator records; unsupported leaves stop only their current list segment.
[[nodiscard]] ParsedFieldList parse_field_list(const std::map<std::uint32_t, TypeNode>& types,
                                               std::uint32_t field_index,
                                               std::set<std::uint32_t>& visiting) {
    ParsedFieldList result;
    const auto iterator = types.find(field_index);
    if (iterator == types.end() || iterator->second.leaf != 0x1203U || !visiting.insert(field_index).second)
        return result;

    const auto bytes = payload(iterator->second);
    const auto read_u32 = [bytes](std::size_t position) -> std::optional<std::uint32_t> {
        if (position + 4U > bytes.size())
            return std::nullopt;
        return static_cast<std::uint32_t>(bytes[position]) |
               (static_cast<std::uint32_t>(bytes[position + 1U]) << 8U) |
               (static_cast<std::uint32_t>(bytes[position + 2U]) << 16U) |
               (static_cast<std::uint32_t>(bytes[position + 3U]) << 24U);
    };
    const auto read_name = [bytes](std::size_t& position) -> std::optional<std::string> {
        const auto begin = position;
        while (position < bytes.size() && bytes[position] != 0U)
            ++position;
        if (position >= bytes.size())
            return std::nullopt;
        std::string name(reinterpret_cast<const char*>(bytes.data() + begin), position - begin);
        ++position;
        return name;
    };
    std::size_t position = 0;
    while (position + 2U <= bytes.size()) {
        // CodeView aligns field records with LF_PAD bytes whose low nibble advances past the marker itself.
        while (position < bytes.size() && bytes[position] >= 0xf0U)
            position += std::max<std::size_t>(1U, bytes[position] & 0x0fU);
        if (position + 2U > bytes.size())
            break;
        const auto leaf = static_cast<std::uint16_t>(bytes[position]) |
                          (static_cast<std::uint16_t>(bytes[position + 1U]) << 8U);
        position += 2U;
        if (leaf == 0x150dU) { // LF_MEMBER
            if (position + 6U > bytes.size())
                break;
            const auto type_index = read_u32(position + 2U);
            if (!type_index)
                break;
            position += 6U; // Member attributes plus type index.
            const auto offset = numeric_leaf(bytes, position);
            if (!offset || offset->first < 0 ||
                static_cast<std::uint64_t>(offset->first) > std::numeric_limits<std::uint32_t>::max())
                break;
            position = offset->second;
            const auto name = read_name(position);
            if (!name)
                break;
            recode::analyzer::PdbTypeFieldRecord field;
            field.name = *name;
            field.type_index = *type_index;
            field.offset = static_cast<std::uint32_t>(offset->first);
            if (const auto field_type = types.find(*type_index);
                field_type != types.end() && field_type->second.leaf == 0x1205U) { // LF_BITFIELD
                const auto bitfield = payload(field_type->second);
                if (bitfield.size() >= 6U) {
                    field.type_index = static_cast<std::uint32_t>(bitfield[0]) |
                                       (static_cast<std::uint32_t>(bitfield[1]) << 8U) |
                                       (static_cast<std::uint32_t>(bitfield[2]) << 16U) |
                                       (static_cast<std::uint32_t>(bitfield[3]) << 24U);
                    field.bit_size = bitfield[4];
                    field.bit_offset = bitfield[5];
                }
            }
            result.fields.push_back(std::move(field));
        } else if (leaf == 0x1502U) { // LF_ENUMERATE
            if (position + 2U > bytes.size())
                break;
            position += 2U; // Enumerator attributes.
            const auto value = numeric_leaf(bytes, position);
            if (!value)
                break;
            position = value->second;
            const auto name = read_name(position);
            if (!name)
                break;
            result.enum_values.push_back(recode::analyzer::PdbTypeEnumValueRecord{*name, value->first});
        } else if (leaf == 0x150eU) { // LF_STMEMBER
            if (position + 6U > bytes.size())
                break;
            const auto type_index = read_u32(position + 2U);
            const auto name = [&]() -> std::optional<std::string> {
                position += 6U;
                return read_name(position);
            }();
            if (!type_index || !name)
                break;
            recode::analyzer::PdbTypeFieldRecord field;
            field.name = *name;
            field.type_index = *type_index;
            field.static_member = true;
            result.fields.push_back(std::move(field));
        } else if (leaf == 0x1400U) { // LF_BCLASS
            if (position + 6U > bytes.size())
                break;
            const auto type_index = read_u32(position + 2U);
            if (!type_index)
                break;
            position += 6U;
            const auto offset = numeric_leaf(bytes, position);
            if (!offset || offset->first < 0 ||
                static_cast<std::uint64_t>(offset->first) > std::numeric_limits<std::uint32_t>::max())
                break;
            position = offset->second;
            result.fields.push_back(recode::analyzer::PdbTypeFieldRecord{
                .type_index = *type_index, .offset = static_cast<std::uint32_t>(offset->first), .base_class = true});
        } else if (leaf == 0x1401U || leaf == 0x1402U) { // LF_VBCLASS / LF_IVBCLASS
            if (position + 10U > bytes.size())
                break;
            const auto type_index = read_u32(position + 2U);
            if (!type_index)
                break;
            position += 10U; // Attributes, base type, and virtual-base-pointer type.
            const auto virtual_offset = numeric_leaf(bytes, position);
            if (!virtual_offset)
                break;
            position = virtual_offset->second;
            const auto vbtable_index = numeric_leaf(bytes, position);
            if (!vbtable_index)
                break;
            position = vbtable_index->second;
            result.fields.push_back(recode::analyzer::PdbTypeFieldRecord{
                .type_index = *type_index, .base_class = true, .virtual_base = true});
        } else if (leaf == 0x1404U) { // LF_INDEX continuation
            // LF_INDEX carries two bytes of CodeView padding before its continuation type index.
            if (const auto continuation = read_u32(position + 2U)) {
                auto continued = parse_field_list(types, *continuation, visiting);
                result.fields.insert(result.fields.end(), std::make_move_iterator(continued.fields.begin()),
                                     std::make_move_iterator(continued.fields.end()));
                result.enum_values.insert(result.enum_values.end(),
                                          std::make_move_iterator(continued.enum_values.begin()),
                                          std::make_move_iterator(continued.enum_values.end()));
            }
            position += 6U;
        } else if (leaf == 0x1511U) { // LF_ONEMETHOD
            if (position + 6U > bytes.size())
                break;
            const auto attributes = static_cast<std::uint16_t>(bytes[position]) |
                                    (static_cast<std::uint16_t>(bytes[position + 1U]) << 8U);
            position += 6U; // Member attributes and method type index.
            const auto method_property = (attributes >> 2U) & 0x07U;
            if ((method_property == 4U || method_property == 6U) && position + 4U <= bytes.size())
                position += 4U; // Introducing virtual methods carry a vtable offset before their name.
            if (!read_name(position))
                break;
        } else if (leaf == 0x150fU) { // LF_METHOD
            if (position + 6U > bytes.size())
                break;
            position += 6U; // Overload count and method-list type index.
            if (!read_name(position))
                break;
        } else if (leaf == 0x1510U || leaf == 0x1512U) { // LF_NESTTYPE / LF_NESTTYPEEX
            if (position + 6U > bytes.size())
                break;
            position += 6U; // Nested-type attributes and type index.
            if (!read_name(position))
                break;
        } else if (leaf == 0x1409U) { // LF_VFUNCTAB
            if (position + 6U > bytes.size())
                break;
            position += 6U;
        } else if (leaf == 0x1403U) { // LF_FRIENDCLS
            if (position + 6U > bytes.size())
                break;
            position += 6U;
        } else if (leaf == 0x140aU) { // LF_FRIENDFCN
            if (position + 4U > bytes.size())
                break;
            position += 4U;
            if (!read_name(position))
                break;
        } else if (leaf == 0x140cU) { // LF_VFUNCOFF
            if (position + 8U > bytes.size())
                break;
            position += 8U;
        } else {
            // Unknown field leaves are not guessed because their byte length is not encoded in this list segment.
            break;
        }
    }
    visiting.erase(field_index);
    return result;
}

/// Converts one CodeView call-convention byte to the Ghidra-compatible source spelling.
/// @param value CodeView's CV_call_e byte from a procedure or member-function record.
/// @return Source-level calling-convention keyword used by PDB signatures.
[[nodiscard]] std::string calling_convention(std::uint8_t value);

/// Resolves a type index using supported primitive, modifier, pointer, array, alias, aggregate, bit-field, and procedure
/// CodeView records.
[[nodiscard]] std::string describe_type(const std::map<std::uint32_t, TypeNode>& types, std::uint32_t index,
                                        std::set<std::uint32_t>& visiting) {
    if (const auto primitive = primitive_type_name(index); !primitive.empty())
        return primitive;
    const auto iterator = types.find(index);
    if (iterator == types.end())
        return "type_0x" + [&] {
            std::ostringstream stream;
            stream << std::hex << index;
            return stream.str();
        }();
    if (!visiting.insert(index).second)
        return "recursive_type";
    const auto cleanup = [&] { visiting.erase(index); };
    const auto bytes = payload(iterator->second);
    std::string result;
    ByteReader reader(bytes);
    switch (iterator->second.leaf) {
        case 0x1001U: { // LF_MODIFIER
            const auto underlying = reader.u32();
            result = underlying ? describe_type(types, *underlying, visiting) : "modifier";
            break;
        }
        case 0x1002U: { // LF_POINTER
            const auto underlying = reader.u32();
            const auto attributes = reader.u32();
            static_cast<void>(attributes);
            result = underlying ? describe_type(types, *underlying, visiting) + " *" : "void *";
            break;
        }
        case 0x1205U: { // LF_BITFIELD
            const auto underlying = reader.u32();
            result = underlying ? describe_type(types, *underlying, visiting) : "bitfield";
            break;
        }
        case 0x1503U: { // LF_ARRAY
            const auto element = reader.u32();
            const auto index_type = reader.u32();
            static_cast<void>(index_type);
            const auto size = numeric_leaf(bytes, reader.position());
            if (size)
                static_cast<void>(reader.seek(size->second));
            const auto name = reader.string();
            static_cast<void>(name);
            // CodeView records array storage bytes rather than element count; the structured importer resolves the
            // count from the referenced element descriptor before materializing the canonical array type.
            result = element ? describe_type(types, *element, visiting) + "[bytes=" +
                                   std::to_string(size ? size->first : 0) + "]"
                             : "array";
            break;
        }
        case 0x1504U:
        case 0x1505U:
        case 0x1506U:
        case 0x1507U: {
            if (iterator->second.leaf == 0x1507U) {
                static_cast<void>(reader.seek(12U));
            } else {
                const auto size = numeric_leaf(bytes, 16U);
                if (!size || !reader.seek(size->second)) {
                    result = "anonymous";
                    break;
                }
            }
            const auto name = reader.string();
            result = name ? *name : "anonymous";
            break;
        }
        case 0x150aU: { // LF_ALIAS
            const auto underlying = reader.u32();
            const auto name = reader.string();
            static_cast<void>(underlying);
            result = name ? *name : "alias";
            break;
        }
        case 0x1008U: { // LF_PROCEDURE
            const auto return_type = reader.u32();
            const auto call_convention = reader.u8();
            const auto attributes = reader.u8();
            const auto count = reader.u16();
            const auto argument_list = reader.u32();
            static_cast<void>(attributes);
            static_cast<void>(count);
            result = (return_type ? describe_type(types, *return_type, visiting) : "void") + " " +
                     (call_convention ? calling_convention(*call_convention) : std::string{});
            if (argument_list)
                result += " (" + describe_type(types, *argument_list, visiting) + ")";
            break;
        }
        case 0x1201U: { // LF_ARGLIST
            const auto count = reader.u32();
            std::vector<std::string> arguments;
            if (count && *count < 0x10000U) {
                for (std::uint32_t argument = 0; argument < *count; ++argument) {
                    const auto type_index = reader.u32();
                    if (!type_index)
                        break;
                    arguments.push_back(describe_type(types, *type_index, visiting));
                }
            }
            result = std::accumulate(
                arguments.begin(), arguments.end(), std::string{},
                [](std::string left, const std::string& right) { return left.empty() ? right : left + ", " + right; });
            break;
        }
        default:
            result = "";
            break;
    }
    cleanup();
    return result;
}

/// Extracts a null-terminated name from a symbol payload at a fixed offset.
[[nodiscard]] std::optional<std::string> payload_string(std::span<const std::uint8_t> bytes, std::size_t offset) {
    if (offset >= bytes.size())
        return std::nullopt;
    ByteReader reader(bytes.subspan(offset));
    return reader.string();
}

/// Converts one CodeView procedure calling-convention byte to a Ghidra spelling.
[[nodiscard]] std::string calling_convention(std::uint8_t value) {
    switch (value) {
        case 0x04:
            return "__fastcall";
        case 0x07:
        case 0x08:
            return "__stdcall";
        case 0x0b:
            return "__thiscall";
        default:
            return "__cdecl";
    }
}

/// Parses supported procedure/data/public/section CodeView records.
void parse_symbol_records(std::span<const std::uint8_t> bytes, std::vector<PdbSymbol>& output) {
    // CV_PROCFLAGS assigns IsNoReturn to bit 3 in S_GPROC32/S_LPROC32 and their ID variants.
    constexpr std::uint8_t codeview_proc_flag_no_return = 1U << 3U;
    ByteReader reader(bytes);
    while (reader.remaining() >= 4U) {
        const auto record_start = reader.position();
        const auto length = reader.u16();
        const auto kind = reader.u16();
        if (!length || !kind || *length < 2U || *length - 2U > reader.remaining())
            break;
        const auto record = reader.bytes(*length - 2U);
        if (!record)
            break;
        const auto payload_bytes = *record;
        PdbSymbol symbol;
        if (*kind == 0x110fU || *kind == 0x1110U || *kind == 0x1146U || *kind == 0x1147U) {
            if (payload_bytes.size() < 35U)
                continue;
            auto read32 = [&](std::size_t offset) {
                return static_cast<std::uint32_t>(payload_bytes[offset]) |
                       (static_cast<std::uint32_t>(payload_bytes[offset + 1U]) << 8U) |
                       (static_cast<std::uint32_t>(payload_bytes[offset + 2U]) << 16U) |
                       (static_cast<std::uint32_t>(payload_bytes[offset + 3U]) << 24U);
            };
            symbol.kind = "procedure";
            symbol.function = true;
            symbol.type_index = read32(24U);
            symbol.offset = read32(28U);
            symbol.section =
                static_cast<std::uint16_t>(payload_bytes[32U]) | (static_cast<std::uint16_t>(payload_bytes[33U]) << 8U);
            symbol.no_return = (payload_bytes[34U] & codeview_proc_flag_no_return) != 0U;
            symbol.size = read32(12U);
            if (const auto name = payload_string(payload_bytes, 35U))
                symbol.name = *name;
        } else if (*kind == 0x110cU || *kind == 0x110dU) { // S_LDATA32/S_GDATA32
            if (payload_bytes.size() < 10U)
                continue;
            symbol.kind = "data";
            // Keep the local/global distinction so clients such as fixture tooling can avoid indexing stack-local
            // and function-static records as module-global data symbols.
            symbol.global = *kind == 0x110dU;
            symbol.type_index = static_cast<std::uint32_t>(payload_bytes[0]) |
                                (static_cast<std::uint32_t>(payload_bytes[1U]) << 8U) |
                                (static_cast<std::uint32_t>(payload_bytes[2U]) << 16U) |
                                (static_cast<std::uint32_t>(payload_bytes[3U]) << 24U);
            symbol.offset = static_cast<std::uint32_t>(payload_bytes[4U]) |
                            (static_cast<std::uint32_t>(payload_bytes[5U]) << 8U) |
                            (static_cast<std::uint32_t>(payload_bytes[6U]) << 16U) |
                            (static_cast<std::uint32_t>(payload_bytes[7U]) << 24U);
            symbol.section =
                static_cast<std::uint16_t>(payload_bytes[8U]) | (static_cast<std::uint16_t>(payload_bytes[9U]) << 8U);
            if (const auto name = payload_string(payload_bytes, 10U))
                symbol.name = *name;
        } else if (*kind == 0x110eU) { // S_PUB32
            if (payload_bytes.size() < 10U)
                continue;
            symbol.kind = "public";
            symbol.global = true;
            symbol.offset = static_cast<std::uint32_t>(payload_bytes[4U]) |
                            (static_cast<std::uint32_t>(payload_bytes[5U]) << 8U) |
                            (static_cast<std::uint32_t>(payload_bytes[6U]) << 16U) |
                            (static_cast<std::uint32_t>(payload_bytes[7U]) << 24U);
            symbol.section =
                static_cast<std::uint16_t>(payload_bytes[8U]) | (static_cast<std::uint16_t>(payload_bytes[9U]) << 8U);
            if (const auto name = payload_string(payload_bytes, 10U))
                symbol.name = *name;
        } else if (*kind == 0x1137U) { // S_COFFGROUP
            if (payload_bytes.size() < 14U)
                continue;
            symbol.kind = "section";
            symbol.size = static_cast<std::uint32_t>(payload_bytes[0]) |
                          (static_cast<std::uint32_t>(payload_bytes[1U]) << 8U) |
                          (static_cast<std::uint32_t>(payload_bytes[2U]) << 16U) |
                          (static_cast<std::uint32_t>(payload_bytes[3U]) << 24U);
            symbol.offset = static_cast<std::uint32_t>(payload_bytes[8U]) |
                            (static_cast<std::uint32_t>(payload_bytes[9U]) << 8U) |
                            (static_cast<std::uint32_t>(payload_bytes[10U]) << 16U) |
                            (static_cast<std::uint32_t>(payload_bytes[11U]) << 24U);
            symbol.section =
                static_cast<std::uint16_t>(payload_bytes[12U]) | (static_cast<std::uint16_t>(payload_bytes[13U]) << 8U);
            if (const auto name = payload_string(payload_bytes, 14U))
                symbol.name = *name;
        }
        if (!symbol.name.empty() && symbol.section != 0U) {
            static_cast<void>(record_start);
            output.push_back(std::move(symbol));
        }
    }
}

/// Reads the DBI module records and their local symbol streams.
void parse_module_symbols(const std::vector<std::uint8_t>& dbi, const MsfFile& msf, std::vector<PdbSymbol>& symbols) {
    if (dbi.size() < 64U)
        return;
    const auto read32 = [&](std::size_t offset) {
        return static_cast<std::uint32_t>(dbi[offset]) | (static_cast<std::uint32_t>(dbi[offset + 1U]) << 8U) |
               (static_cast<std::uint32_t>(dbi[offset + 2U]) << 16U) |
               (static_cast<std::uint32_t>(dbi[offset + 3U]) << 24U);
    };
    const auto module_bytes = read32(24U);
    const std::size_t module_begin = 64U;
    if (module_bytes > dbi.size() - module_begin)
        return;
    const auto module_end = module_begin + module_bytes;
    std::size_t position = module_begin;
    while (position + 64U <= module_end) {
        const std::size_t record_begin = position;
        position += 32U; // module pointer and SC600 contribution
        position += 2U;  // flags
        const auto stream =
            static_cast<std::uint16_t>(dbi[position]) | (static_cast<std::uint16_t>(dbi[position + 1U]) << 8U);
        position += 2U;
        const auto local_size = read32(position);
        position += 12U; // local symbols, old lines, C13 lines
        position += 2U;  // contributing files
        position = (position + 3U) & ~std::size_t{3U};
        position += 4U; // Reserved CodeView name-table offset fields.
        position += 8U; // name table indexes
        auto skip_string = [&] {
            while (position < module_end && dbi[position] != 0U)
                ++position;
            if (position < module_end)
                ++position;
        };
        skip_string();
        skip_string();
        position = (position + 3U) & ~std::size_t{3U};
        if (position <= record_begin || position > module_end)
            break;
        if (const auto stream_bytes = msf.stream(stream); stream_bytes && local_size <= stream_bytes->size()) {
            const std::size_t symbol_begin = 4U;
            if (symbol_begin <= stream_bytes->size() && local_size <= stream_bytes->size() - symbol_begin)
                parse_symbol_records(std::span<const std::uint8_t>(*stream_bytes).subspan(symbol_begin, local_size),
                                     symbols);
        }
    }
}

/// Builds a procedure signature from an LF_PROCEDURE and LF_ARGLIST pair.
[[nodiscard]] std::optional<std::pair<std::string, std::vector<std::string>>>
procedure_from_nodes(const std::map<std::uint32_t, TypeNode>& nodes, std::uint32_t index);

/// Builds bounded LF_PROCEDURE ABI evidence, including its calling convention and variadic sentinel.
[[nodiscard]] std::optional<PdbProcedureAbiSignature>
procedure_abi_from_nodes(const std::map<std::uint32_t, TypeNode>& nodes, std::uint32_t index);

/// Builds a member signature from an LF_MFUNCTION and LF_ARGLIST pair while preserving implicit receiver identity.
[[nodiscard]] std::optional<PdbMemberFunctionSignature>
member_function_from_nodes(const std::map<std::uint32_t, TypeNode>& nodes, std::uint32_t index);

/// Splits the final C++ identifier from a qualified CodeView name without treating template scopes as namespaces.
/// @param qualified_name CodeView's complete type spelling, possibly containing nested namespace and template parts.
/// @return Namespace prefix and final name, or an empty namespace for an unqualified spelling.
[[nodiscard]] std::pair<std::string, std::string> split_type_namespace(std::string_view qualified_name) {
    std::size_t namespace_separator = std::string_view::npos;
    std::int32_t template_depth{};
    for (std::size_t index = 0; index + 1U < qualified_name.size(); ++index) {
        if (qualified_name[index] == '<')
            ++template_depth;
        else if (qualified_name[index] == '>')
            template_depth = std::max<std::int32_t>(0, template_depth - 1);
        else if (template_depth == 0 && qualified_name[index] == ':' && qualified_name[index + 1U] == ':') {
            namespace_separator = index;
            ++index;
        }
    }
    if (namespace_separator == std::string_view::npos)
        return {{}, std::string{qualified_name}};
    return {std::string{qualified_name.substr(0U, namespace_separator)},
            std::string{qualified_name.substr(namespace_separator + 2U)}};
}

/// Parses PDB identity, TPI declarations, DBI module symbols, and global symbols.
[[nodiscard]] std::expected<PdbFile, PdbError> parse_pdb(const std::filesystem::path& path) {
    telemetry::Span reader_span{"analyzer.pdb.reader", telemetry::current_operation_id(),
                                telemetry::SpanKind::internal, "analyzer"};
    std::vector<std::uint8_t> bytes;
    {
        telemetry::Span file_span{"analyzer.pdb.reader.file_io", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "analyzer"};
        auto input = read_file(path);
        if (!input) {
            file_span.attribute("recode.pdb.error_category", "file_io");
            file_span.fail("PDB input could not be read");
            reader_span.attribute("recode.pdb.failure_stage", "file_io");
            reader_span.fail("PDB input could not be read");
            return std::unexpected(input.error());
        }
        bytes = std::move(*input);
        file_span.attribute("recode.pdb.input_bytes", static_cast<std::int64_t>(bytes.size()));
        file_span.result("read");
    }
    const auto input_size = bytes.size();
    std::expected<MsfFile, PdbError> msf = std::unexpected(error("MSF stage was not completed"));
    {
        telemetry::Span msf_span{"analyzer.pdb.reader.msf_directory", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "analyzer"};
        msf = MsfFile::parse(std::move(bytes));
        if (!msf) {
            msf_span.attribute("recode.pdb.error_category", "msf_container");
            msf_span.fail("PDB MSF container or stream directory is invalid");
            reader_span.attribute("recode.pdb.failure_stage", "msf_directory");
            reader_span.fail("PDB MSF container or stream directory is invalid");
            return std::unexpected(msf.error());
        }
        msf_span.result("streams_materialized");
    }
    const auto info = msf->stream(1U);
    const auto tpi = msf->stream(2U);
    const auto dbi = msf->stream(3U);
    if (!info || info->size() < 28U || !tpi || !dbi) {
        reader_span.attribute("recode.pdb.failure_stage", "required_stream_validation");
        reader_span.fail("PDB is missing a required metadata stream");
        return std::unexpected(error("PDB is missing the required PDB, TPI, or DBI stream"));
    }
    ByteReader info_reader(*info);
    const auto version = info_reader.u32();
    const auto signature = info_reader.u32();
    const auto age = info_reader.u32();
    const auto guid_bytes = info_reader.bytes(16U);
    if (!version || !signature || !age || !guid_bytes) {
        reader_span.attribute("recode.pdb.failure_stage", "identity_stream");
        reader_span.fail("PDB identity stream is truncated");
        return std::unexpected(error("PDB identity stream is truncated"));
    }
    PdbFile file;
    file.identity.version = *version;
    file.identity.signature = *signature;
    file.identity.age = *age;
    std::copy(guid_bytes->begin(), guid_bytes->end(), file.identity.guid.begin());
    std::expected<std::map<std::uint32_t, TypeNode>, PdbError> type_nodes =
        std::unexpected(error("TPI stage was not completed"));
    {
        telemetry::Span tpi_span{"analyzer.pdb.reader.tpi", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "analyzer"};
        tpi_span.attribute("recode.pdb.tpi_bytes", static_cast<std::int64_t>(tpi->size()));
        type_nodes = parse_types(*tpi);
        if (!type_nodes) {
            tpi_span.attribute("recode.pdb.error_category", "tpi_records");
            tpi_span.fail("PDB TPI records are invalid");
            reader_span.attribute("recode.pdb.failure_stage", "tpi");
            reader_span.fail("PDB TPI records are invalid");
            return std::unexpected(type_nodes.error());
        }
        tpi_span.attribute("recode.pdb.type_record_count", static_cast<std::int64_t>(type_nodes->size()));
        tpi_span.result("parsed");
    }
    if (!type_nodes)
        return std::unexpected(type_nodes.error());
    std::set<std::uint32_t> visiting;
    for (const auto& [index, node] : *type_nodes) {
        visiting.clear();
        file.type_names.emplace(index, describe_type(*type_nodes, index, visiting));
    }
    // Keep all supported graph nodes, including anonymous wrappers, so project promotion can resolve declarations
    // by TPI identity instead of attempting to reverse-engineer a lossy display spelling.
    const auto read_u32_at = [](std::span<const std::uint8_t> bytes, std::size_t offset)
        -> std::optional<std::uint32_t> {
        if (offset + 4U > bytes.size())
            return std::nullopt;
        return static_cast<std::uint32_t>(bytes[offset]) |
               (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
               (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
               (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
    };
    const auto argument_indices = [&](std::uint32_t argument_list_index, std::uint32_t expected_count,
                                      recode::analyzer::PdbTypeRecord& record) {
        const auto argument_list = type_nodes->find(argument_list_index);
        if (argument_list == type_nodes->end() || argument_list->second.leaf != 0x1201U)
            return;
        ByteReader reader(payload(argument_list->second));
        const auto listed_count = reader.u32();
        if (!listed_count || *listed_count != expected_count || *listed_count > 0x10000U)
            return;
        for (std::uint32_t ordinal = 0U; ordinal < *listed_count; ++ordinal) {
            const auto argument_type = reader.u32();
            if (!argument_type)
                return;
            if (*argument_type == std::numeric_limits<std::uint32_t>::max()) {
                record.variadic = ordinal + 1U == *listed_count;
                if (!record.variadic)
                    record.parameter_type_indices.clear();
                return;
            }
            record.parameter_type_indices.push_back(*argument_type);
        }
    };
    for (const auto& [index, node] : *type_nodes) {
        const auto bytes_node = payload(node);
        recode::analyzer::PdbTypeRecord record;
        record.type_index = index;
        bool supported = true;
        std::uint32_t field_list_index{};
        std::uint32_t name_offset{};
        std::string display_kind;
        switch (node.leaf) {
            case 0x1001U: // LF_MODIFIER
                record.kind = "modifier";
                record.element_type_index = read_u32_at(bytes_node, 0U).value_or(0U);
                supported = record.element_type_index != 0U;
                break;
            case 0x1002U: // LF_POINTER
                record.kind = "pointer";
                record.element_type_index = read_u32_at(bytes_node, 0U).value_or(0U);
                supported = record.element_type_index != 0U;
                break;
            case 0x1008U: { // LF_PROCEDURE
                if (bytes_node.size() < 12U)
                    break;
                record.kind = "procedure";
                record.return_type_index = read_u32_at(bytes_node, 0U).value_or(0U);
                record.calling_convention = calling_convention(bytes_node[4U]);
                const auto parameter_count = static_cast<std::uint32_t>(bytes_node[6U]) |
                                             (static_cast<std::uint32_t>(bytes_node[7U]) << 8U);
                argument_indices(read_u32_at(bytes_node, 8U).value_or(0U), parameter_count, record);
                supported = record.return_type_index != 0U;
                break;
            }
            case 0x1009U: { // LF_MFUNCTION
                if (bytes_node.size() < 24U)
                    break;
                record.kind = "procedure";
                record.member_function = true;
                record.return_type_index = read_u32_at(bytes_node, 0U).value_or(0U);
                record.class_type_index = read_u32_at(bytes_node, 4U).value_or(0U);
                record.element_type_index = read_u32_at(bytes_node, 8U).value_or(0U); // Implicit receiver.
                record.calling_convention = calling_convention(bytes_node[12U]);
                const auto parameter_count = static_cast<std::uint32_t>(bytes_node[14U]) |
                                             (static_cast<std::uint32_t>(bytes_node[15U]) << 8U);
                if (record.element_type_index != 0U)
                    record.parameter_type_indices.push_back(record.element_type_index);
                argument_indices(read_u32_at(bytes_node, 16U).value_or(0U), parameter_count, record);
                supported = record.return_type_index != 0U && record.class_type_index != 0U;
                break;
            }
            case 0x1205U: // LF_BITFIELD
                record.kind = "bitfield";
                record.element_type_index = read_u32_at(bytes_node, 0U).value_or(0U);
                if (bytes_node.size() >= 6U) {
                    record.bit_size = bytes_node[4U];
                    record.bit_offset = bytes_node[5U];
                }
                supported = record.element_type_index != 0U;
                break;
            case 0x1503U: { // LF_ARRAY
                record.kind = "array";
                record.element_type_index = read_u32_at(bytes_node, 0U).value_or(0U);
                if (const auto size = numeric_leaf(bytes_node, 8U); size && size->first >= 0 &&
                    static_cast<std::uint64_t>(size->first) <= std::numeric_limits<std::uint32_t>::max())
                    record.size = static_cast<std::uint32_t>(size->first);
                supported = record.element_type_index != 0U;
                break;
            }
            case 0x1504U: // LF_CLASS
            case 0x1505U: // LF_STRUCTURE
            case 0x1506U: { // LF_UNION
                const auto fixed_size_offset = node.leaf == 0x1506U ? 8U : 16U;
                if (bytes_node.size() < fixed_size_offset)
                    break;
                record.kind = node.leaf == 0x1506U ? "union" : "struct";
                display_kind = record.kind;
                field_list_index = read_u32_at(bytes_node, 4U).value_or(0U);
                const auto properties = static_cast<std::uint16_t>(bytes_node[2U]) |
                                        (static_cast<std::uint16_t>(bytes_node[3U]) << 8U);
                record.forward_reference = (properties & 0x0080U) != 0U;
                record.packed = (properties & 0x0001U) != 0U;
                record.nested = (properties & 0x0008U) != 0U;
                const auto size = numeric_leaf(bytes_node, fixed_size_offset);
                if (size && size->first >= 0 &&
                    static_cast<std::uint64_t>(size->first) <= std::numeric_limits<std::uint32_t>::max()) {
                    record.size = static_cast<std::uint32_t>(size->first);
                    name_offset = static_cast<std::uint32_t>(size->second);
                }
                break;
            }
            case 0x1507U: { // LF_ENUM
                if (bytes_node.size() < 12U)
                    break;
                record.kind = "enum";
                display_kind = "enum";
                record.element_type_index = read_u32_at(bytes_node, 4U).value_or(0U);
                field_list_index = read_u32_at(bytes_node, 8U).value_or(0U);
                const auto properties = static_cast<std::uint16_t>(bytes_node[2U]) |
                                        (static_cast<std::uint16_t>(bytes_node[3U]) << 8U);
                record.forward_reference = (properties & 0x0080U) != 0U;
                name_offset = 12U;
                break;
            }
            case 0x150aU: // LF_ALIAS
                if (bytes_node.size() < 5U)
                    break;
                record.kind = "typedef";
                display_kind = "typedef";
                record.element_type_index = read_u32_at(bytes_node, 0U).value_or(0U);
                name_offset = 4U;
                supported = record.element_type_index != 0U;
                break;
            default:
                supported = false;
                break;
        }
        if (!supported || record.kind.empty())
            continue;
        if (supported && (node.leaf == 0x1504U || node.leaf == 0x1505U || node.leaf == 0x1506U ||
                          node.leaf == 0x1507U)) {
            visiting.clear();
            const auto fields = parse_field_list(*type_nodes, field_list_index, visiting);
            record.fields = fields.fields;
            record.enum_values = fields.enum_values;
        }
        if (supported && node.leaf == 0x1009U) {
            const auto member = member_function_from_nodes(*type_nodes, index);
            supported = member.has_value();
            if (member)
                record.variadic = member->variadic;
        }
        if (supported && (node.leaf == 0x1008U || node.leaf == 0x1009U)) {
            if (record.member_function) {
                const auto member = member_function_from_nodes(*type_nodes, index);
                supported = member.has_value();
                if (member)
                    record.variadic = member->variadic;
            } else {
                const auto procedure = procedure_abi_from_nodes(*type_nodes, index);
                supported = procedure.has_value();
                if (procedure)
                    record.variadic = procedure->variadic;
            }
        }
        if (!supported)
            continue;
        if (name_offset != 0U) {
            ByteReader name_reader(bytes_node);
            if (!name_reader.seek(name_offset))
                continue;
            const auto qualified_name = name_reader.string();
            if (!qualified_name)
                continue;
            const auto [namespace_name, name] = split_type_namespace(*qualified_name);
            record.namespace_name = namespace_name;
            record.name = name;
            // Forward references stay in the indexed graph for type resolution, but only complete declarations form
            // standalone type summaries for consumers that cannot merge declarations across the TPI stream.
            if ((node.leaf == 0x1504U || node.leaf == 0x1505U || node.leaf == 0x1506U ||
                 node.leaf == 0x1507U || node.leaf == 0x150aU) && !name.empty() && !record.forward_reference) {
                PdbType declaration;
                declaration.name = *qualified_name;
                declaration.index = index;
                declaration.kind = display_kind;
                declaration.size = record.size;
                for (const auto& field : record.fields) {
                    if (field.static_member)
                        declaration.fields.emplace_back(field.name, "static");
                    else if (field.base_class)
                        declaration.fields.emplace_back(
                            std::string{"base "} + (file.type_names.contains(field.type_index)
                                                        ? file.type_names.at(field.type_index)
                                                        : std::string{"type_"} + std::to_string(field.type_index)),
                            "@" + std::to_string(field.offset));
                    else if (node.leaf == 0x1507U)
                        declaration.fields.emplace_back(field.name, std::to_string(field.offset));
                    else {
                        std::set<std::uint32_t> field_type_visiting;
                        declaration.fields.emplace_back(
                            field.name, describe_type(*type_nodes, field.type_index, field_type_visiting) + " @" +
                                            std::to_string(field.offset));
                    }
                }
                for (const auto& value : record.enum_values)
                    declaration.fields.emplace_back(value.name, std::to_string(value.value));
                file.types.push_back(std::move(declaration));
            }
        }
        file.type_records.push_back(std::move(record));
    }
    reader_span.attribute("recode.pdb.type_declaration_count", static_cast<std::int64_t>(file.types.size()));
    reader_span.attribute("recode.pdb.type_graph_node_count", static_cast<std::int64_t>(file.type_records.size()));
    std::vector<PdbSymbol> symbols;
    {
        telemetry::Span symbol_span{"analyzer.pdb.reader.symbol_records", telemetry::current_operation_id(),
                                    telemetry::SpanKind::internal, "analyzer"};
        symbol_span.attribute("recode.pdb.dbi_bytes", static_cast<std::int64_t>(dbi->size()));
        parse_module_symbols(*dbi, *msf, symbols);
        if (dbi->size() >= 22U) {
            const auto symbol_stream =
                static_cast<std::uint16_t>((*dbi)[20U]) | (static_cast<std::uint16_t>((*dbi)[21U]) << 8U);
            if (const auto stream = msf->stream(symbol_stream); stream && stream->size() >= 4U)
                // DBI SymRecordStream is already a sequence of CodeView records; only module streams have a four-byte
                // signature prefix. Skipping these bytes hid early global data symbols such as S_GDATA32.
                parse_symbol_records(std::span<const std::uint8_t>(*stream), symbols);
        }
        symbol_span.attribute("recode.pdb.symbol_records_decoded", static_cast<std::int64_t>(symbols.size()));
        symbol_span.attribute("recode.pdb.function_records_decoded",
                              static_cast<std::int64_t>(std::count_if(symbols.begin(), symbols.end(),
                                                                     [](const auto& symbol) { return symbol.function; })));
        symbol_span.attribute("recode.pdb.data_records_decoded",
                              static_cast<std::int64_t>(std::count_if(symbols.begin(), symbols.end(),
                                                                     [](const auto& symbol) { return !symbol.function; })));
        symbol_span.result("decoded");
    }
    const auto decoded_symbol_count = symbols.size();
    std::sort(symbols.begin(), symbols.end(), [](const PdbSymbol& left, const PdbSymbol& right) {
        // PDBs can contain both an S_PUB32 record and a typed S_GDATA32/S_GPROC32 record for one address. Keep the
        // typed record before its public alias so deduplication cannot discard the type index or procedure flags.
        const auto kind_priority = [](const PdbSymbol& symbol) {
            if (symbol.function)
                return 0U;
            if (symbol.kind == "data")
                return 1U;
            if (symbol.kind == "public")
                return 2U;
            return 3U;
        };
        return std::tuple{left.section, left.offset, left.name, !left.function, !left.no_return,
                          kind_priority(left), !left.global} <
               std::tuple{right.section, right.offset, right.name, !right.function, !right.no_return,
                          kind_priority(right), !right.global};
    });
    symbols.erase(std::unique(symbols.begin(), symbols.end(), [](const PdbSymbol& left, const PdbSymbol& right) {
                      return left.section == right.section && left.offset == right.offset && left.name == right.name;
                  }),
                  symbols.end());
    for (const auto& symbol : symbols)
        if (symbol.function)
            if (const auto procedure = procedure_from_nodes(*type_nodes, symbol.type_index))
                file.procedure_signatures.emplace(symbol.type_index, *procedure);
    for (const auto& symbol : symbols)
        if (symbol.function)
            if (const auto procedure = procedure_abi_from_nodes(*type_nodes, symbol.type_index))
                file.procedure_abi_signatures.emplace(symbol.type_index, *procedure);
    for (const auto& symbol : symbols)
        if (symbol.function)
            if (const auto member = member_function_from_nodes(*type_nodes, symbol.type_index))
                file.member_function_signatures.emplace(symbol.type_index, *member);
    file.symbols = std::move(symbols);
    reader_span.attribute("recode.pdb.input_bytes", static_cast<std::int64_t>(input_size));
    reader_span.attribute("recode.pdb.identity_version", static_cast<std::int64_t>(file.identity.version));
    reader_span.attribute("recode.pdb.identity_age", static_cast<std::int64_t>(file.identity.age));
    reader_span.attribute("recode.pdb.symbol_count", static_cast<std::int64_t>(file.symbols.size()));
    reader_span.attribute("recode.pdb.duplicate_symbol_records",
                          static_cast<std::int64_t>(decoded_symbol_count - file.symbols.size()));
    reader_span.attribute("recode.pdb.procedure_signature_count",
                          static_cast<std::int64_t>(file.procedure_signatures.size()));
    reader_span.attribute("recode.pdb.procedure_abi_signature_count",
                          static_cast<std::int64_t>(file.procedure_abi_signatures.size()));
    reader_span.attribute("recode.pdb.member_function_signature_count",
                          static_cast<std::int64_t>(file.member_function_signatures.size()));
    reader_span.result("parsed_identity_unverified");
    return file;
}

/// Parses LF_PROCEDURE and LF_ARGLIST records into bounded ABI evidence for runtime consumers.
/// @param nodes Parsed TPI records whose referenced indexes remain valid for this PDB parse.
/// @param index LF_PROCEDURE type index referenced by a function symbol.
/// @return Return type, explicit parameters, calling convention, and variadic evidence, or no value for unsupported
/// or malformed records.
[[nodiscard]] std::optional<PdbProcedureAbiSignature>
procedure_abi_from_nodes(const std::map<std::uint32_t, TypeNode>& nodes, std::uint32_t index) {
    const auto iterator = nodes.find(index);
    if (iterator == nodes.end() || iterator->second.leaf != 0x1008U)
        return std::nullopt;
    const auto bytes = payload(iterator->second);
    if (bytes.size() < 12U)
        return std::nullopt;
    ByteReader reader(bytes);
    const auto return_index = reader.u32();
    const auto callconv = reader.u8();
    const auto attributes = reader.u8();
    const auto parameter_count = reader.u16();
    const auto argument_list = reader.u32();
    static_cast<void>(attributes);
    if (!return_index || !callconv || !parameter_count || !argument_list || *parameter_count > 0x10000U)
        return std::nullopt;
    const auto arguments = nodes.find(*argument_list);
    if (arguments == nodes.end() || arguments->second.leaf != 0x1201U)
        return std::nullopt;
    ByteReader argument_reader(payload(arguments->second));
    const auto listed_count = argument_reader.u32();
    if (!listed_count || *listed_count != *parameter_count || *listed_count > 0x10000U)
        return std::nullopt;

    PdbProcedureAbiSignature signature;
    signature.return_type_index = *return_index;
    signature.calling_convention = calling_convention(*callconv);
    std::set<std::uint32_t> visiting;
    signature.return_type = describe_type(nodes, *return_index, visiting);
    signature.parameter_types.reserve(*listed_count);
    for (std::uint32_t ordinal = 0U; ordinal < *listed_count; ++ordinal) {
        const auto parameter_index = argument_reader.u32();
        if (!parameter_index)
            return std::nullopt;
        if (*parameter_index == std::numeric_limits<std::uint32_t>::max()) {
            // CodeView includes the sentinel in the list count but it is metadata, not a callable parameter.
            signature.variadic = true;
            if (ordinal + 1U != *listed_count)
                return std::nullopt;
            break;
        }
        visiting.clear();
        signature.parameter_types.push_back(describe_type(nodes, *parameter_index, visiting));
    }
    return signature;
}

/// Returns a procedure's source spelling and argument types from TPI records.
[[nodiscard]] std::optional<std::pair<std::string, std::vector<std::string>>>
procedure_from_nodes(const std::map<std::uint32_t, TypeNode>& nodes, std::uint32_t index) {
    const auto iterator = nodes.find(index);
    if (iterator == nodes.end() || iterator->second.leaf != 0x1008U)
        return std::nullopt;
    const auto bytes = payload(iterator->second);
    if (bytes.size() < 12U)
        return std::nullopt;
    const auto return_index = static_cast<std::uint32_t>(bytes[0]) | (static_cast<std::uint32_t>(bytes[1U]) << 8U) |
                              (static_cast<std::uint32_t>(bytes[2U]) << 16U) |
                              (static_cast<std::uint32_t>(bytes[3U]) << 24U);
    const auto callconv = bytes[4U];
    const auto argument_list = static_cast<std::uint32_t>(bytes[8U]) | (static_cast<std::uint32_t>(bytes[9U]) << 8U) |
                               (static_cast<std::uint32_t>(bytes[10U]) << 16U) |
                               (static_cast<std::uint32_t>(bytes[11U]) << 24U);
    std::set<std::uint32_t> visiting;
    const auto return_type = describe_type(nodes, return_index, visiting);
    std::vector<std::string> arguments;
    if (const auto args = nodes.find(argument_list); args != nodes.end() && args->second.leaf == 0x1201U) {
        ByteReader reader(payload(args->second));
        const auto count = reader.u32();
        if (count && *count < 0x10000U) {
            for (std::uint32_t argument = 0; argument < *count; ++argument) {
                const auto type_index = reader.u32();
                if (!type_index)
                    break;
                visiting.clear();
                arguments.push_back(describe_type(nodes, *type_index, visiting));
            }
        }
    }
    return std::pair{return_type + " " + calling_convention(callconv), arguments};
}

/// Builds one bounded member-function prototype from the CodeView method, receiver, and argument-list records.
/// @param nodes Parsed TPI nodes retained for this synchronous PDB read.
/// @param index LF_MFUNCTION type index referenced by an S_GPROC32 or S_LPROC32 symbol.
/// @return Return, receiver, and parameter spellings with constructor/adjustment evidence, or no value for
/// unsupported or truncated records.
[[nodiscard]] std::optional<PdbMemberFunctionSignature>
member_function_from_nodes(const std::map<std::uint32_t, TypeNode>& nodes, std::uint32_t index) {
    const auto iterator = nodes.find(index);
    if (iterator == nodes.end() || iterator->second.leaf != 0x1009U)
        return std::nullopt;
    const auto bytes = payload(iterator->second);
    if (bytes.size() < 24U)
        return std::nullopt;
    ByteReader reader(bytes);
    const auto return_index = reader.u32();
    const auto class_index = reader.u32();
    const auto this_index = reader.u32();
    const auto callconv = reader.u8();
    const auto attributes = reader.u8();
    const auto parameter_count = reader.u16();
    const auto argument_list = reader.u32();
    const auto this_adjust = reader.u32();
    if (!return_index || !class_index || !this_index || !callconv || !parameter_count || !argument_list || !this_adjust ||
        *parameter_count > 0x10000U)
        return std::nullopt;

    PdbMemberFunctionSignature signature;
    signature.class_type_index = *class_index;
    signature.return_type_index = *return_index;
    signature.calling_convention = calling_convention(*callconv);
    std::set<std::uint32_t> visiting;
    signature.class_type = describe_type(nodes, *class_index, visiting);
    visiting.clear();
    signature.return_type = describe_type(nodes, *return_index, visiting);
    visiting.clear();
    signature.has_this_pointer = *this_index != 0U;
    if (signature.has_this_pointer)
        signature.this_type = describe_type(nodes, *this_index, visiting);
    // FunctionMsAttributes decodes bit 1 as an instance constructor and bit 2 as a constructor with virtual bases;
    // Ghidra treats either as a constructor and derives its result from the receiver pointer.
    constexpr std::uint8_t instance_constructor_flag{1U << 1U};
    constexpr std::uint8_t virtual_base_constructor_flag{1U << 2U};
    signature.constructor =
        (*attributes & (instance_constructor_flag | virtual_base_constructor_flag)) != 0U;
    signature.has_this_adjustment = static_cast<std::int32_t>(*this_adjust) != 0;
    const auto arguments = nodes.find(*argument_list);
    if (arguments == nodes.end() || arguments->second.leaf != 0x1201U)
        return std::nullopt;
    ByteReader argument_reader(payload(arguments->second));
    const auto listed_count = argument_reader.u32();
    if (!listed_count || *listed_count != *parameter_count || *listed_count > 0x10000U)
        return std::nullopt;
    signature.parameter_types.reserve(*listed_count);
    for (std::uint32_t ordinal = 0U; ordinal < *listed_count; ++ordinal) {
        const auto parameter_index = argument_reader.u32();
        if (!parameter_index)
            return std::nullopt;
        if (*parameter_index == std::numeric_limits<std::uint32_t>::max()) {
            // The sentinel counts as LF_ARGLIST metadata but does not describe a formal parameter.
            signature.variadic = true;
            if (ordinal + 1U != *listed_count)
                return std::nullopt;
            break;
        }
        visiting.clear();
        signature.parameter_types.push_back(describe_type(nodes, *parameter_index, visiting));
    }
    return signature;
}

} // namespace

/// Formats the PDB GUID with the same field order used by CodeView RSDS records.
std::string PdbIdentity::guid_string() const {
    const auto u16 = [&](std::size_t offset) {
        return static_cast<std::uint16_t>(guid[offset]) | (static_cast<std::uint16_t>(guid[offset + 1U]) << 8U);
    };
    const auto u32 = [&] {
        return static_cast<std::uint32_t>(guid[0]) | (static_cast<std::uint32_t>(guid[1U]) << 8U) |
               (static_cast<std::uint32_t>(guid[2U]) << 16U) | (static_cast<std::uint32_t>(guid[3U]) << 24U);
    };
    std::ostringstream stream;
    stream << std::hex << std::setfill('0') << std::setw(8) << u32() << '-' << std::setw(4) << u16(4U) << '-'
           << std::setw(4) << u16(6U) << '-';
    for (std::size_t index = 8U; index < 10U; ++index)
        stream << std::setw(2) << static_cast<unsigned>(guid[index]);
    stream << '-';
    for (std::size_t index = 10U; index < 16U; ++index)
        stream << std::setw(2) << static_cast<unsigned>(guid[index]);
    return stream.str();
}

/// Rejects a PDB whose identity cannot be proven to belong to any CodeView record in the loaded PE.
/// @param identity PDB information-stream identity containing its age and GUID or signature.
/// @param debug_entries Immutable debug-directory rows parsed from the same PE image used by the analyzer.
/// @return Success for an exact supported identity match; otherwise a diagnostic suitable for analyzer logs.
std::expected<void, PdbError>
validate_pe_code_view_identity(const PdbIdentity& identity, std::span<const pe::DebugDirectoryEntry> debug_entries) {
    bool has_code_view_record{};
    bool has_supported_identity{};
    for (const auto& entry : debug_entries) {
        if (entry.type != pe::DebugType::code_view || !entry.code_view)
            continue;
        has_code_view_record = true;
        const auto& code_view = *entry.code_view;
        if (!code_view.valid)
            continue;

        if (code_view.signature == "RSDS" && code_view.identifier.size() == identity.guid.size()) {
            has_supported_identity = true;
            if (code_view.age == identity.age && std::ranges::equal(code_view.identifier, identity.guid))
                return {};
            continue;
        }
        if (code_view.signature != "NB10" || code_view.identifier.size() != 8U)
            continue;

        has_supported_identity = true;
        // NB10 stores the PDB timestamp and age as two little-endian 32-bit fields after its signature.
        const auto decode_u32 = [](std::span<const std::uint8_t> bytes, std::size_t offset) {
            return static_cast<std::uint32_t>(bytes[offset]) |
                   (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
                   (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
                   (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
        };
        const auto timestamp = decode_u32(code_view.identifier, 0U);
        const auto embedded_age = decode_u32(code_view.identifier, 4U);
        if (timestamp == identity.signature && embedded_age == identity.age && code_view.age == identity.age)
            return {};
    }

    if (!has_code_view_record)
        return std::unexpected(PdbError{"Loaded PE does not contain a CodeView PDB reference"});
    if (!has_supported_identity)
        return std::unexpected(PdbError{"Loaded PE does not contain a supported valid CodeView PDB identity"});
    return std::unexpected(PdbError{"Configured PDB identity does not match the loaded PE CodeView reference"});
}

/// Returns a primitive or named type spelling for a type index when available.
std::string PdbFile::type_name(std::uint32_t type_index) const {
    if (const auto primitive = primitive_type_name(type_index); !primitive.empty())
        return primitive;
    const auto iterator = type_names.find(type_index);
    return iterator == type_names.end() || iterator->second.empty() ? "undefined" : iterator->second;
}

/// Returns no legacy procedure signature when the compact result lacks matching TPI index data.
/// @param type_index CodeView procedure type index stored by the referenced function symbol.
/// @return Return and explicit parameter spellings, or no value when the index was not parsed.
std::optional<std::pair<std::string, std::vector<std::string>>>
PdbFile::procedure_signature(std::uint32_t type_index) const {
    const auto iterator = procedure_signatures.find(type_index);
    return iterator == procedure_signatures.end() ? std::nullopt : std::optional{iterator->second};
}

/// Returns bounded calling-convention evidence when the compact PDB result contains an LF_PROCEDURE.
/// @param type_index CodeView type index stored on an ordinary function symbol.
/// @return Parsed ordinary procedure ABI evidence, or no value when the index is absent or unsupported.
std::optional<PdbProcedureAbiSignature> PdbFile::procedure_abi_signature(std::uint32_t type_index) const {
    const auto iterator = procedure_abi_signatures.find(type_index);
    return iterator == procedure_abi_signatures.end() ? std::nullopt : std::optional{iterator->second};
}

/// Returns bounded hidden-receiver evidence when the compact PDB result contains an LF_MFUNCTION.
/// @param type_index CodeView type index stored on a member function symbol.
/// @return Parsed member ABI evidence, or no value when the index is absent or unsupported.
std::optional<PdbMemberFunctionSignature> PdbFile::member_function_signature(std::uint32_t type_index) const {
    const auto iterator = member_function_signatures.find(type_index);
    return iterator == member_function_signatures.end() ? std::nullopt : std::optional{iterator->second};
}

/// Opens and parses one raw Microsoft PDB 7.0 file.
std::expected<PdbFile, PdbError> PdbReader::parse(const std::filesystem::path& path) {
    return parse_pdb(path);
}

} // namespace recode::pdb::universal

namespace recode::analyzer {
namespace {

namespace telemetry = recode::observability::telemetry;

/// Carries one normalized symbol basename and the namespace path parsed from its CodeView spelling.
struct PdbSymbolPath {
    /// Basename used as the primary label and decompiler declaration.
    std::string name;
    /// Ordered namespace components, joined with `::`, or empty for global symbols.
    std::string namespace_name;
};

/// Splits a CodeView C++ symbol spelling like Ghidra's template-aware `SymbolPathParser`.
/// @param spelling Original readable PDB label, which may contain nested templates and local scopes.
/// @return Sanitized basename and namespace path; unqualified labels remain global.
[[nodiscard]] PdbSymbolPath pdb_symbol_path(std::string_view spelling) {
    std::vector<std::string_view> components;
    const auto split = [&](bool honor_nesting) {
        components.clear();
        std::size_t component_start{};
        std::int32_t template_depth{};
        std::int32_t parentheses_depth{};
        for (std::size_t index = 0U; index + 1U < spelling.size(); ++index) {
            if (spelling[index] == ':' && spelling[index + 1U] == ':' &&
                (!honor_nesting || (template_depth == 0 && parentheses_depth == 0))) {
                if (index > component_start)
                    components.push_back(spelling.substr(component_start, index - component_start));
                component_start = index + 2U;
                ++index;
                continue;
            }
            if (!honor_nesting)
                continue;
            if (spelling[index] == '<')
                ++template_depth;
            else if (spelling[index] == '>')
                --template_depth;
            else if (spelling[index] == '(')
                ++parentheses_depth;
            else if (spelling[index] == ')')
                --parentheses_depth;
        }
        components.push_back(spelling.substr(component_start));
        return template_depth == 0 && parentheses_depth == 0;
    };
    if (!split(true))
        static_cast<void>(split(false));

    const auto normalize_component = [](std::string_view component) {
        // Ghidra converts anonymous-namespace spelling and embedded local scopes before replacing invalid spaces.
        std::string normalized{component};
        constexpr std::string_view anonymous_namespace{"`anonymous-namespace'"};
        for (std::size_t position = normalized.find(anonymous_namespace); position != std::string::npos;
             position = normalized.find(anonymous_namespace, position + 1U))
            normalized.replace(position, anonymous_namespace.size(), "`anonymous namespace'");

        if (normalized.size() >= 3U && normalized.front() == '`' && normalized.back() == '\'') {
            const auto digits = std::string_view{normalized}.substr(1U, normalized.size() - 2U);
            if (!digits.empty() && std::ranges::all_of(digits, [](char value) {
                    return value >= '0' && value <= '9';
                }))
                normalized = "__l" + std::string{digits};
        }
        for (auto& character : normalized) {
            // CodeView names in this path are UTF-8 text; ASCII whitespace covers the PDB spellings Ghidra rewrites.
            if (character == ' ' || character == '\t' || character == '\r' || character == '\n')
                character = '_';
        }
        return normalized;
    };

    PdbSymbolPath result;
    result.name = normalize_component(components.back());
    for (std::size_t index = 0U; index + 1U < components.size(); ++index) {
        if (!result.namespace_name.empty())
            result.namespace_name += "::";
        result.namespace_name += normalize_component(components[index]);
    }
    if (result.name.empty())
        result.name = normalize_component(spelling);
    return result;
}

/// Summarizes imported type graph nodes, names, procedure signatures, and explicit procedure flags without per-record telemetry.
struct PdbApplySummary {
    /// Number of supported CodeView TPI graph nodes newly accepted by the analysis context.
    std::size_t type_records_added{};
    /// Number of function records examined from the parsed symbol stream.
    std::size_t function_candidates{};
    /// Number of global data records examined from the parsed symbol stream.
    std::size_t global_candidates{};
    /// Number of supported function and data records without a mapped PE address.
    std::size_t unmapped_symbols{};
    /// Number of PDB-specific records newly accepted by the analysis context.
    std::size_t pdb_records_added{};
    /// Number of general imported-symbol records newly accepted by the analysis context.
    std::size_t imported_symbols_added{};
    /// Number of function objects created from PDB procedure records.
    std::size_t functions_created{};
    /// Number of Ghidra-style one-byte function placeholders created before code analysis.
    std::size_t function_placeholders_created{};
    /// Number of existing PE-provider function bodies expanded after their PDB entry code was disassembled.
    std::size_t provider_function_bodies_rebuilt{};
    /// Number of function names promoted from PDB procedure records.
    std::size_t function_names_promoted{};
    /// Number of ordinary procedure ABI signatures newly committed from supported LF_PROCEDURE records.
    std::size_t function_signatures_applied{};
    /// Number of newly applied no-return flags from procedure records.
    std::size_t no_return_flags_applied{};
    /// Number of global data names promoted from PDB data records.
    std::size_t global_names_promoted{};
    /// Number of PDB global or module data records that created a non-overlapping Listing data unit.
    std::size_t data_objects_created{};
    /// True when cooperative cancellation stopped the symbol walk early.
    bool cancelled{};
};

/// Finds a PDB beside a file-loaded image without trusting the directory embedded in an untrusted CodeView record.
/// @param image PE image whose source path and validated CodeView records identify a possible sibling PDB.
/// @return Existing sibling PDB path, preferring the CodeView basename, or no value when the image has no local match.
[[nodiscard]] std::optional<std::filesystem::path> find_adjacent_pdb(const pe::LoadedPeImage& image) {
    const auto& source_path = image.source_path();
    if (source_path.empty()) {
        return std::nullopt;
    }
    const auto directory = source_path.parent_path();
    const auto existing_file = [](const std::filesystem::path& candidate) {
        std::error_code error;
        return std::filesystem::is_regular_file(candidate, error) && !error;
    };

    for (const auto& entry : image.debug_entries()) {
        if (!entry.code_view || !entry.code_view->valid || entry.code_view->path.empty()) {
            continue;
        }
        // The PE's CodeView record commonly contains a build-machine absolute path; retain only its basename so an
        // executable cannot make analysis open an arbitrary unrelated path from the host filesystem.
        const auto separator = entry.code_view->path.find_last_of("/\\");
        const std::string_view filename = separator == std::string::npos
                                              ? std::string_view{entry.code_view->path}
                                              : std::string_view{entry.code_view->path}.substr(separator + 1U);
        if (filename.empty() || filename == "." || filename == ".." || filename.find(':') != std::string_view::npos) {
            continue;
        }
        const auto candidate = directory / std::filesystem::path{filename};
        if (existing_file(candidate)) {
            return candidate;
        }
    }

    // Some producers omit a usable CodeView basename while still following the conventional executable/PDB pairing.
    auto executable_named_pdb = source_path;
    executable_named_pdb.replace_extension(".pdb");
    if (existing_file(executable_named_pdb)) {
        return executable_named_pdb;
    }
    return std::nullopt;
}

/// Converts a PDB section/offset pair into a preferred-image address.
[[nodiscard]] std::optional<Address> pdb_address(const AnalysisContext& context, std::uint16_t section,
                                                 std::uint32_t offset) {
    if (section == 0U || section > context.image().sections().size())
        return std::nullopt;
    const auto& pe_section = context.image().sections()[section - 1U];
    const auto rva = static_cast<std::uint64_t>(pe_section.virtual_address) + offset;
    const auto address = context.image().rva_to_va(static_cast<pe::Rva>(rva));
    return address ? std::optional<Address>{*address} : std::nullopt;
}

/// Applies supported PDB types, names, ordinary procedure signatures, and explicit no-return attributes.
/// @param context Mutable PE analysis state receiving imported types, names, ABI facts, and procedure behavior flags.
/// @param pdb Fully parsed PDB identity, TPI graph, and supported symbol records.
/// @param cancellation Cooperative cancellation signal checked between type and symbol records.
/// @return Aggregate accepted, skipped, promoted, signature, and cancellation counts for this apply pass.
PdbApplySummary apply_pdb(AnalysisContext& context, const recode::pdb::universal::PdbFile& pdb,
                          CancellationToken& cancellation) {
    PdbApplySummary summary;
    const std::uint32_t pointer_width = context.image().optional_header().pe32_plus ? 8U : 4U;
    // Cache only referenced types and cap retained entries; it is released with this PDB application pass.
    constexpr std::size_t type_size_cache_limit = 16'384U;
    std::unordered_map<std::uint32_t, std::optional<std::uint32_t>> type_size_cache;
    std::unordered_set<std::uint32_t> resolving_type_sizes;
    std::function<std::optional<std::uint32_t>(std::uint32_t, std::uint32_t)> type_size;
    type_size = [&](std::uint32_t type_index, std::uint32_t depth) -> std::optional<std::uint32_t> {
        if (depth >= 64U)
            return std::nullopt;
        if (type_index < 0x1000U) {
            const std::uint32_t mode = type_index & 0x0700U;
            if (mode != 0U)
                return pointer_width;
            switch (type_index & 0x00FFU) {
                case 0x0008U: // HRESULT
                case 0x0012U: // long
                case 0x0022U: // unsigned long
                case 0x0074U: // int
                case 0x0075U: // unsigned int
                case 0x0040U: // float
                    return 4U;
                case 0x0010U: // signed char
                case 0x0020U: // unsigned char
                case 0x0068U: // __int8
                case 0x0069U: // unsigned __int8
                case 0x0070U: // char
                case 0x007CU: // char8_t
                case 0x0030U: // bool
                    return 1U;
                case 0x0011U: // short
                case 0x0021U: // unsigned short
                case 0x0071U: // wchar_t
                case 0x0072U: // short
                case 0x0073U: // unsigned short
                case 0x007AU: // char16_t
                    return 2U;
                case 0x0013U: // __int64
                case 0x0023U: // unsigned __int64
                case 0x0076U: // __int64
                case 0x0077U: // unsigned __int64
                case 0x0041U: // double
                    return 8U;
                case 0x007BU: // char32_t
                    return 4U;
                default:
                    return std::nullopt;
            }
        }
        if (const auto cached = type_size_cache.find(type_index); cached != type_size_cache.end())
            return cached->second;
        if (!resolving_type_sizes.insert(type_index).second)
            return std::nullopt;
        const auto record = std::ranges::lower_bound(pdb.type_records, type_index,
                                                     {}, &recode::analyzer::PdbTypeRecord::type_index);
        std::optional<std::uint32_t> resolved;
        if (record != pdb.type_records.end() && record->type_index == type_index) {
            if (record->size != 0U) {
                resolved = record->size;
            } else if (record->kind == "pointer") {
                resolved = pointer_width;
            } else if (record->element_type_index != 0U &&
                       (record->kind == "modifier" || record->kind == "typedef" || record->kind == "enum" ||
                        record->kind == "bitfield")) {
                resolved = type_size(record->element_type_index, depth + 1U);
            }
        }
        resolving_type_sizes.erase(type_index);
        if (type_size_cache.size() < type_size_cache_limit)
            type_size_cache.emplace(type_index, resolved);
        return resolved;
    };
    // Apply TPI graph nodes before function symbols so signature promotion can resolve exact aggregate and alias types.
    for (const auto& type : pdb.type_records) {
        if (cancellation.is_cancelled()) {
            summary.cancelled = true;
            break;
        }
        summary.type_records_added += context.add_pdb_type(type);
    }
    if (summary.cancelled)
        return summary;

    // Procedure records carry explicit source types but no parameter storage; leave locations to ABI recovery and
    // reject incomplete signatures so they cannot replace stronger existing facts with placeholders. Match Ghidra's
    // symbol application phases: globals, publics, and linker groups are applied before module procedure symbols.
    auto symbols = pdb.symbols;
    std::stable_sort(symbols.begin(), symbols.end(), [](const auto& left, const auto& right) {
        const auto application_order = [](const auto& symbol) {
            if (symbol.kind == "data" && symbol.global)
                return 0;
            if (symbol.kind == "public")
                return 1;
            if (symbol.kind == "section")
                return 2;
            return symbol.function ? 3 : 4;
        };
        return application_order(left) < application_order(right);
    });
    for (const auto& symbol : symbols) {
        if (cancellation.is_cancelled()) {
            summary.cancelled = true;
            break;
        }
        const bool address_label = symbol.kind == "public" || symbol.kind == "section";
        if (!symbol.function && symbol.kind != "data" && !address_label)
            continue;
        if (symbol.function)
            ++summary.function_candidates;
        else
            ++summary.global_candidates;
        const auto address = pdb_address(context, symbol.section, symbol.offset);
        if (!address) {
            ++summary.unmapped_symbols;
            continue;
        }
        const auto symbol_path = pdb_symbol_path(symbol.name);
        if (symbol.function && !context.options().pdb_function_rvas.empty()) {
            // A focused analysis still imports data names but disassembles only the caller-selected PDB procedures.
            const auto image_base = context.image().optional_header().image_base;
            if (*address < image_base ||
                std::ranges::find(context.options().pdb_function_rvas, *address - image_base) ==
                    context.options().pdb_function_rvas.end())
                continue;
        }
        if (address_label) {
            // Ghidra's PublicSymbolApplier and PeCoffGroupSymbolApplier create labels directly; they do not promote
            // these records to functions or attach them to the PDB-symbol model.
            const bool already_at_address = std::ranges::any_of(context.symbols(), [&](const SymbolRecord& existing) {
                return existing.address == *address &&
                       (existing.mangled_name == symbol.name || existing.demangled_name == symbol.name);
            });
            if (!already_at_address) {
                summary.imported_symbols_added += context.add_symbol(
                    SymbolRecord{*address, symbol.name, symbol.name, {}, "label", false, true,
                                 SymbolSource::imported});
            }
            continue;
        }
        const std::string type = symbol.kind == "procedure" ? "function" : symbol.kind;
        const auto display_name = !symbol.function &&
                                          (symbol_path.name != symbol.name || !symbol_path.namespace_name.empty())
                                      ? symbol_path.name
                                      : std::string{};
        summary.pdb_records_added += context.add_pdb_symbol(
            PdbSymbolRecord{*address, symbol.name, symbol_path.namespace_name, type, symbol.size,
                            symbol.function, false, symbol.no_return, symbol.type_index, display_name});
        const bool imported_symbol_added = context.add_symbol(
            SymbolRecord{*address, {}, symbol_path.name, symbol_path.namespace_name, type, false,
                         true, SymbolSource::imported});
        summary.imported_symbols_added += imported_symbol_added;
        if (!symbol.function) {
            summary.global_names_promoted += imported_symbol_added;
            if (symbol.kind == "data" && symbol.name.find("`vftable'") == std::string::npos &&
                (*address != context.image().optional_header().image_base ||
                 pdb.type_name(symbol.type_index) == "_IMAGE_DOS_HEADER")) {
                const std::string data_type = pdb.type_name(symbol.type_index);
                if (const auto size = type_size(symbol.type_index, 0U); size && *size != 0U && data_type != "undefined" &&
                    data_type != "unknown") {
                    summary.data_objects_created += context.add_data(DataObject{*address, *size, data_type}) ? 1U : 0U;
                }
            }
            continue;
        }
        const auto* existing_function = context.function_at(*address);
        if (existing_function == nullptr) {
            const bool created = context.create_function_placeholder(*address, symbol_path.name);
            summary.functions_created += created ? 1U : 0U;
            summary.function_placeholders_created += created ? 1U : 0U;
        } else if (existing_function->provider_end && context.instructions().contains(*address)) {
            // PE unwind loading creates a one-address provider placeholder before PDB symbols arrive. Once the PDB
            // pass has materialized its code, rebuild that bounded body so the placeholder cannot survive as a fake
            // one-byte function at pass completion.
            summary.provider_function_bodies_rebuilt += context.rebuild_function_body(*address) ? 1U : 0U;
        }
        if (symbol.function && !context.options().pdb_function_rvas.empty()) {
            // The RPC snapshot path imports only explicitly selected PDB procedures. Materialize those selected
            // entries before snapshot generation so their durable decompilation has Listing-owned instructions;
            // an unfiltered PDB pass keeps Ghidra-compatible placeholder behavior and does not sweep every PDB
            // function body. The selected symbol can already be a blank placeholder from earlier analyzers.
            const auto* selected_function = context.function_at(*address);
            if (selected_function && !context.instructions().contains(*address))
                static_cast<void>(context.disassemble_flow(*address));
            summary.provider_function_bodies_rebuilt += context.rebuild_function_body(*address) ? 1U : 0U;
        }
        // Ghidra applies the PDB label with imported source priority; analysis priority would leave a same-priority
        // decorated/imported primary label in place and hide this readable, unqualified spelling from reports.
        summary.function_names_promoted +=
            context.set_function_name(*address, symbol_path.name, SymbolSource::imported, symbol_path.namespace_name);
        const auto has_supported_spelling = [](std::string_view type) {
            return !type.empty() && type != "unknown" && !type.starts_with("undefined") &&
                   !type.starts_with("type_0x");
        };
        const auto apply_signature = [&](std::string_view calling_convention, std::string_view return_type,
                                         std::span<const std::string> explicit_parameter_types, bool variadic,
                                         std::string_view receiver_type = {}) {
            if (!has_supported_spelling(return_type) ||
                (receiver_type.size() != 0U && !has_supported_spelling(receiver_type)) ||
                !std::ranges::all_of(explicit_parameter_types, has_supported_spelling))
                return;

            std::vector<FunctionParameter> parameters;
            parameters.reserve(explicit_parameter_types.size() + (receiver_type.empty() ? 0U : 1U));
            if (!receiver_type.empty()) {
                // CodeView stores `this` outside LF_ARGLIST; materialize it first so the AMD64 register ABI and
                // generated declaration agree on RCX before the method's explicit RDX/R8/... parameters.
                FunctionParameter receiver;
                receiver.name = "this";
                receiver.type = receiver_type;
                parameters.push_back(std::move(receiver));
            }
            for (std::size_t index = 0U; index < explicit_parameter_types.size(); ++index) {
                FunctionParameter parameter;
                parameter.name = "param_" + std::to_string(index + 1U);
                parameter.type = explicit_parameter_types[index];
                parameters.push_back(std::move(parameter));
            }
            if (context.set_function_signature(*address, std::string{calling_convention}, std::string{return_type},
                                               std::move(parameters), variadic, true, SymbolSource::imported, false,
                                               symbol.type_index))
                ++summary.function_signatures_applied;
        };

        if (const auto member = pdb.member_function_signature(symbol.type_index)) {
            // Ghidra maps LF_MFUNCTION's receiver to __thiscall and uses its pointer type as a constructor result.
            // A zero this-type index denotes a static member function: retain its declared convention and explicit
            // parameters without synthesizing a receiver. Adjusted instance receivers still need thunk-specific
            // lowering, so leave those signatures untouched.
            if (!member->has_this_adjustment) {
                if (member->has_this_pointer && has_supported_spelling(member->this_type)) {
                    const auto& return_type = member->constructor ? member->this_type : member->return_type;
                    apply_signature("__thiscall", return_type, member->parameter_types, member->variadic,
                                    member->this_type);
                } else if (!member->has_this_pointer && !member->constructor) {
                    apply_signature(member->calling_convention, member->return_type, member->parameter_types,
                                    member->variadic);
                }
            }
        } else if (const auto procedure = pdb.procedure_abi_signature(symbol.type_index)) {
            apply_signature(procedure->calling_convention, procedure->return_type, procedure->parameter_types,
                            procedure->variadic);
        }
        if (symbol.no_return) {
            // A debug record's explicit non-returning attribute is independent of whether the function name is known.
            if (context.set_function_no_return(*address, true)) {
                ++summary.no_return_flags_applied;
                if (context.options().create_analysis_bookmarks) {
                    static_cast<void>(context.add_bookmark(
                        Bookmark{*address, "Non-Returning Function", "PDB procedure flag"}));
                }
            }
        }
    }
    if (context.options().create_analysis_bookmarks)
        static_cast<void>(context.add_bookmark(
            Bookmark{context.image().optional_header().image_base, "PDB Universal",
                     "PDB Loaded: " + pdb.identity.guid_string() + " age " + std::to_string(pdb.identity.age)}));
    return summary;
}

} // namespace

/// Returns the platform-independent PDB Universal analyzer contract.
/// @remarks Format analysis precedes block disassembly so the entry-point pass can inspect PDB-created placeholders.
/// @return Scheduler descriptor for the identity-checked PDB import pass.
AnalyzerDescriptor PdbUniversalAnalyzer::descriptor() const {
    return {"PDB Universal", 101, {EventKind::memory_added}, {}};
}

/// Parses the configured raw PDB once per event-driven pass and applies records.
/// @param context Mutable PE analysis state with binary debug metadata and promotion options.
/// @param events Memory events that triggered this analyzer; the PDB pass operates on the full current image.
/// @param cancellation Cooperative signal used to avoid continuing after cancellation.
/// @return None; successful names are applied to context and telemetry reports actual parse/apply outcomes.
void PdbUniversalAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                   CancellationToken& cancellation) {
    // This analyzer is image scoped, so trigger filtering cannot safely omit current CodeView or PDB state.
    static_cast<void>(events);
    telemetry::Span span{"analyzer.pdb_universal", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                         "analyzer"};
    const auto& options = context.options();
    span.attribute("recode.analysis.pdb_universal.enabled", options.pdb_universal);
    span.attribute("recode.analysis.pdb_universal.path_configured", !options.pdb_path.empty());
    span.attribute("recode.analysis.pdb_universal.source_path_available", !context.image().source_path().empty());
    span.attribute("recode.analysis.pdb_universal.identity_match", "not_checked");
    const auto code_view = std::find_if(context.image().debug_entries().begin(), context.image().debug_entries().end(),
                                        [](const auto& entry) { return entry.code_view && entry.code_view->valid; });
    const auto code_view_status = code_view == context.image().debug_entries().end() ? "missing" : "present";
    span.attribute("recode.analysis.pdb_universal.pe_codeview_reference", code_view_status);
    if (code_view != context.image().debug_entries().end()) {
        span.attribute("recode.analysis.pdb_universal.pe_codeview_format", code_view->code_view->signature);
        span.attribute("recode.analysis.pdb_universal.pe_codeview_age",
                       static_cast<std::int64_t>(code_view->code_view->age));
    }
    if (!options.pdb_universal) {
        span.result("disabled");
        return;
    }
    if (cancellation.is_cancelled()) {
        span.result("cancelled_before_parse");
        return;
    }

    auto pdb_path = options.pdb_path;
    std::string_view pdb_path_source = pdb_path.empty() ? "not_found" : "configured";
    if (pdb_path.empty()) {
        // Ghidra locates a matching PDB from the PE's CodeView identity by default; this port uses the safe local
        // subset of that search and still validates the complete identity before any record is applied.
        if (auto adjacent = find_adjacent_pdb(context.image())) {
            pdb_path = std::move(*adjacent);
            pdb_path_source = "image_sibling";
        }
    }
    span.attribute("recode.analysis.pdb_universal.path_resolution", pdb_path_source);
    span.attribute("recode.analysis.pdb_universal.path_available", !pdb_path.empty());
    if (pdb_path.empty()) {
        span.result("path_missing");
        return;
    }

    telemetry::Span parse_span{"analyzer.pdb.parse", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                               "analyzer"};
    const auto parsed = recode::pdb::universal::PdbReader::parse(pdb_path);
    if (!parsed) {
        parse_span.fail(parsed.error().message);
        span.fail("Configured PDB could not be parsed");
        telemetry::log(telemetry::Severity::error, "analyzer", "Configured PDB could not be parsed",
                       std::array{telemetry::Field{"recode.analysis.pdb_universal.identity_match", "not_checked"},
                                  telemetry::Field{"recode.analysis.failure_stage", "parse"},
                                  telemetry::Field{"recode.error.message", parsed.error().message}});
        throw std::runtime_error(parsed.error().message);
    }
    const auto identity_match =
        recode::pdb::universal::validate_pe_code_view_identity(parsed->identity, context.image().debug_entries());
    if (!identity_match) {
        parse_span.attribute("recode.analysis.pdb_universal.identity_match", "mismatch_or_unavailable");
        parse_span.fail(identity_match.error().message);
        span.attribute("recode.analysis.pdb_universal.identity_match", "rejected");
        span.fail("Configured PDB does not match the loaded PE CodeView identity");
        telemetry::log(
            telemetry::Severity::error, "analyzer", "Configured PDB identity did not match the loaded PE",
            std::array{telemetry::Field{"recode.analysis.pdb_universal.identity_match", "rejected"},
                       telemetry::Field{"recode.analysis.failure_stage", "identity_validation"},
                       telemetry::Field{"recode.error.message", identity_match.error().message}});
        throw std::runtime_error(identity_match.error().message);
    }
    parse_span.attribute("recode.analysis.pdb_universal.identity_match", "matched");
    parse_span.attribute("recode.analysis.pdb.guid", parsed->identity.guid_string());
    parse_span.attribute("recode.analysis.pdb.age", static_cast<std::int64_t>(parsed->identity.age));
    parse_span.attribute("recode.analysis.pdb.symbol_count", static_cast<std::int64_t>(parsed->symbols.size()));
    parse_span.attribute("recode.analysis.pdb.function_symbol_count",
                         static_cast<std::int64_t>(std::count_if(parsed->symbols.begin(), parsed->symbols.end(),
                                                                 [](const auto& symbol) { return symbol.function; })));
    parse_span.attribute("recode.analysis.pdb.global_symbol_count",
                         static_cast<std::int64_t>(std::count_if(parsed->symbols.begin(), parsed->symbols.end(),
                                                                 [](const auto& symbol) {
                                                                     return !symbol.function && symbol.kind == "data";
                                                                 })));
    parse_span.result("parsed_identity_verified");

    telemetry::Span apply_span{"analyzer.pdb.apply", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                               "analyzer"};
    const auto summary = apply_pdb(context, *parsed, cancellation);
    apply_span.attribute("recode.analysis.pdb.function_candidate_count",
                         static_cast<std::int64_t>(summary.function_candidates));
    apply_span.attribute("recode.analysis.pdb.type_record_added_count",
                         static_cast<std::int64_t>(summary.type_records_added));
    apply_span.attribute("recode.analysis.pdb.global_candidate_count",
                         static_cast<std::int64_t>(summary.global_candidates));
    apply_span.attribute("recode.analysis.pdb.unmapped_symbol_count",
                         static_cast<std::int64_t>(summary.unmapped_symbols));
    apply_span.attribute("recode.analysis.pdb.record_added_count",
                         static_cast<std::int64_t>(summary.pdb_records_added));
    apply_span.attribute("recode.analysis.pdb.imported_symbol_added_count",
                         static_cast<std::int64_t>(summary.imported_symbols_added));
    apply_span.attribute("recode.analysis.pdb.function_created_count",
                         static_cast<std::int64_t>(summary.functions_created));
    apply_span.attribute("recode.analysis.pdb.function_placeholder_created_count",
                         static_cast<std::int64_t>(summary.function_placeholders_created));
    apply_span.attribute("recode.analysis.pdb.provider_function_body_rebuilt_count",
                         static_cast<std::int64_t>(summary.provider_function_bodies_rebuilt));
    apply_span.attribute("recode.analysis.pdb.function_name_promoted_count",
                         static_cast<std::int64_t>(summary.function_names_promoted));
    apply_span.attribute("recode.analysis.pdb.function_signature_applied_count",
                         static_cast<std::int64_t>(summary.function_signatures_applied));
    apply_span.attribute("recode.analysis.pdb.no_return_flag_count",
                         static_cast<std::int64_t>(summary.no_return_flags_applied));
    apply_span.attribute("recode.analysis.pdb.global_name_promoted_count",
                         static_cast<std::int64_t>(summary.global_names_promoted));
    apply_span.attribute("recode.analysis.pdb.data_object_created_count",
                         static_cast<std::int64_t>(summary.data_objects_created));
    apply_span.result(summary.cancelled ? "cancelled" : "applied");
    span.attribute("recode.analysis.pdb.symbol_count", static_cast<std::int64_t>(parsed->symbols.size()));
    span.attribute("recode.analysis.pdb.type_record_added_count",
                   static_cast<std::int64_t>(summary.type_records_added));
    span.attribute("recode.analysis.pdb.function_name_promoted_count",
                   static_cast<std::int64_t>(summary.function_names_promoted));
    span.attribute("recode.analysis.pdb.function_placeholder_created_count",
                   static_cast<std::int64_t>(summary.function_placeholders_created));
    span.attribute("recode.analysis.pdb.provider_function_body_rebuilt_count",
                   static_cast<std::int64_t>(summary.provider_function_bodies_rebuilt));
    span.attribute("recode.analysis.pdb.function_signature_applied_count",
                   static_cast<std::int64_t>(summary.function_signatures_applied));
    span.attribute("recode.analysis.pdb.no_return_flag_count",
                   static_cast<std::int64_t>(summary.no_return_flags_applied));
    span.attribute("recode.analysis.pdb.global_name_promoted_count",
                   static_cast<std::int64_t>(summary.global_names_promoted));
    span.attribute("recode.analysis.pdb.data_object_created_count",
                   static_cast<std::int64_t>(summary.data_objects_created));
    span.attribute("recode.analysis.pdb_universal.identity_match", "matched");
    span.result(summary.cancelled ? "cancelled_during_apply" : "applied");
    telemetry::log(telemetry::Severity::info, "analyzer", "Applied identity-matched PDB types and procedure metadata",
                   std::array{telemetry::Field{"recode.analysis.pdb.function_candidate_count",
                                               static_cast<std::int64_t>(summary.function_candidates)},
                              telemetry::Field{"recode.analysis.pdb.function_placeholder_created_count",
                                               static_cast<std::int64_t>(summary.function_placeholders_created)},
                              telemetry::Field{"recode.analysis.pdb.provider_function_body_rebuilt_count",
                                               static_cast<std::int64_t>(summary.provider_function_bodies_rebuilt)},
                              telemetry::Field{"recode.analysis.pdb.type_record_added_count",
                                               static_cast<std::int64_t>(summary.type_records_added)},
                              telemetry::Field{"recode.analysis.pdb.function_signature_applied_count",
                                               static_cast<std::int64_t>(summary.function_signatures_applied)},
                              telemetry::Field{"recode.analysis.pdb.no_return_flag_count",
                                               static_cast<std::int64_t>(summary.no_return_flags_applied)},
                              telemetry::Field{"recode.analysis.pdb.data_object_created_count",
                                               static_cast<std::int64_t>(summary.data_objects_created)}});
}

} // namespace recode::analyzer
