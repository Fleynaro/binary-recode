// Implements the PE loader's owned, checked parsing model. The public value types keep file offsets, RVAs, and
// preferred virtual addresses distinct, while `LoadedPeImage` exposes immutable metadata and mapped bytes to
// callers without depending on Ghidra's Program/Memory database. The private Reader and Parser stages validate
// attacker-controlled ranges before decoding headers, mapping sections, and interpreting supported directories.
module;

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

export module pe_loader;

import std;
import recode.observability.telemetry;

// Ported/adapted from Ghidra:
// ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/opinion/PeLoader.java
// ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/PortableExecutable.java
// ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/NTHeader.java
// ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/OptionalHeader.java
// The public model intentionally replaces Program, Memory, AddressFactory, and DB objects with
// owned value types and checked translation methods.

export namespace pe {

namespace telemetry = recode::observability::telemetry;

/// One byte from the original PE file or its mapped image; bytes are retained verbatim unless a parsed value is
/// derived.
using Byte = std::uint8_t;
/// A 32-bit offset relative to the loaded image base; it is not interchangeable with a file offset or virtual address.
using Rva = std::uint32_t;
/// A 64-bit position in the on-disk file, allowing checked arithmetic before conversion to process-sized indices.
using FileOffset = std::uint64_t;
/// A 64-bit preferred virtual address formed from ImageBase plus an in-image RVA after overflow validation.
using Va = std::uint64_t;

/// Identifies a failure found while validating or decoding a PE file.
enum class ParseErrorCode {
    /// Input contains no bytes, so even the DOS signature cannot be examined.
    empty_input,
    /// The file entry point could not open, size, or completely read the requested file.
    io_failure,
    /// A fixed record, string, or declared byte range extends beyond available input.
    truncated,
    /// The DOS header does not contain the required `MZ` signature.
    invalid_dos_signature,
    /// The NT header location does not contain the required `PE\0\0` signature.
    invalid_pe_signature,
    /// `e_lfanew` points before the DOS header end or outside the file.
    invalid_dos_offset,
    /// The optional header has an unsupported magic or omits fields required by its declared format.
    invalid_optional_header,
    /// Section or file alignment values violate the loader's checked mapping requirements.
    invalid_alignment,
    /// The declared image size cannot safely contain the mapped headers and sections.
    invalid_image_size,
    /// The section-header table is incomplete or cannot be represented within the input.
    invalid_section_table,
    /// A section's raw or virtual extent overflows or conflicts with the validated image range.
    invalid_section_range,
    /// A data directory or its referenced table/payload is malformed or out of bounds.
    invalid_directory,
    /// Import descriptors, thunk records, or import names violate their expected structure.
    invalid_import,
    /// Export tables, ordinals, names, or target RVAs are inconsistent or out of range.
    invalid_export,
    /// A base-relocation block or relocation target is malformed.
    invalid_relocation,
    /// Debug directory metadata or a decoded debug payload is malformed.
    invalid_debug_data,
    /// Resource-tree metadata, path entries, or payload ranges are invalid.
    invalid_resource,
    /// A file-offset certificate record is truncated or has an invalid declared extent.
    invalid_certificate,
    /// A structurally valid construct requests behavior this parser does not implement.
    unsupported,
    /// A configured bound or process allocation limit prevents safe completion.
    limit_exceeded,
};

/// Describes whether a successfully returned image contains every requested parse result.
enum class ParseStatus {
    /// Every requested header, symbol table, and enabled directory was decoded successfully.
    complete,
    /// Non-strict mode retained the image but recorded one or more recoverable parse failures.
    partial,
};

/// Carries a stable error category, source offset, and actionable diagnostic.
struct ParseError {
    /// Stable category used by callers to distinguish malformed input from I/O and resource-limit failures.
    ParseErrorCode code{};
    /// Location associated with the failure; raw reads report file offsets and mapped-directory checks may report RVAs.
    FileOffset offset{};
    /// Human-readable diagnostic suitable for logs or user-facing errors; it contains no raw input bytes.
    std::string message;
};

namespace detail {

/// Owns a read-only mapping for large file-backed PE inputs so parsers can use random access without a full heap copy.
class MappedFile final {
public:
    /// Maps one existing file read-only and rejects lengths that cannot be represented by the host process.
    /// @param path File opened for the synchronous PE parse and retained as the source-byte view.
    /// @return Shared mapping owner, or a categorized I/O/resource-limit parse error.
    [[nodiscard]] static std::expected<std::shared_ptr<MappedFile>, ParseError>
    open(const std::filesystem::path& path) {
        auto mapped = std::shared_ptr<MappedFile>{new MappedFile{}};
#if defined(_WIN32)
        mapped->file_handle_ = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_RANDOM_ACCESS, nullptr);
        if (mapped->file_handle_ == INVALID_HANDLE_VALUE)
            return std::unexpected(ParseError{ParseErrorCode::io_failure, 0, "Unable to open PE input for mapping"});
        LARGE_INTEGER length{};
        if (!GetFileSizeEx(mapped->file_handle_, &length) || length.QuadPart < 0)
            return std::unexpected(ParseError{ParseErrorCode::io_failure, 0, "Unable to query mapped PE input size"});
        const auto size = static_cast<std::uint64_t>(length.QuadPart);
        if (size > std::numeric_limits<std::size_t>::max())
            return std::unexpected(ParseError{ParseErrorCode::limit_exceeded, 0,
                                              "PE file is too large for this process address space"});
        mapped->size_ = static_cast<std::size_t>(size);
        if (mapped->size_ == 0U)
            return mapped;
        mapped->mapping_handle_ = CreateFileMappingW(mapped->file_handle_, nullptr, PAGE_READONLY, 0, 0, nullptr);
        if (mapped->mapping_handle_ == nullptr)
            return std::unexpected(ParseError{ParseErrorCode::io_failure, 0, "Unable to create a read-only PE mapping"});
        mapped->view_ = static_cast<const Byte*>(MapViewOfFile(mapped->mapping_handle_, FILE_MAP_READ, 0, 0, 0));
        if (mapped->view_ == nullptr)
            return std::unexpected(ParseError{ParseErrorCode::io_failure, 0, "Unable to map PE input into the process"});
#else
        mapped->file_descriptor_ = ::open(path.c_str(), O_RDONLY);
        if (mapped->file_descriptor_ < 0)
            return std::unexpected(ParseError{ParseErrorCode::io_failure, 0, "Unable to open PE input for mapping"});
        struct stat status {};
        if (::fstat(mapped->file_descriptor_, &status) != 0 || status.st_size < 0)
            return std::unexpected(ParseError{ParseErrorCode::io_failure, 0, "Unable to query mapped PE input size"});
        const auto size = static_cast<std::uint64_t>(status.st_size);
        if (size > std::numeric_limits<std::size_t>::max())
            return std::unexpected(ParseError{ParseErrorCode::limit_exceeded, 0,
                                              "PE file is too large for this process address space"});
        mapped->size_ = static_cast<std::size_t>(size);
        if (mapped->size_ == 0U)
            return mapped;
        const auto view = ::mmap(nullptr, mapped->size_, PROT_READ, MAP_PRIVATE, mapped->file_descriptor_, 0);
        if (view == MAP_FAILED)
            return std::unexpected(ParseError{ParseErrorCode::io_failure, 0, "Unable to map PE input into the process"});
        mapped->view_ = static_cast<const Byte*>(view);
#endif
        return mapped;
    }

    /// Releases the view and operating-system handles after every borrowed source-byte span has expired.
    ~MappedFile() {
#if defined(_WIN32)
        if (view_ != nullptr)
            UnmapViewOfFile(view_);
        if (mapping_handle_ != nullptr)
            CloseHandle(mapping_handle_);
        if (file_handle_ != INVALID_HANDLE_VALUE)
            CloseHandle(file_handle_);
#else
        if (view_ != nullptr)
            ::munmap(const_cast<Byte*>(view_), size_);
        if (file_descriptor_ >= 0)
            ::close(file_descriptor_);
#endif
    }

    /// Returns the immutable full-file view retained by the mapping owner.
    /// @return Borrowed bytes whose lifetime is bounded by this `MappedFile` value.
    [[nodiscard]] std::span<const Byte> bytes() const noexcept {
        return {view_, size_};
    }

private:
    /// Constructs an empty owner whose native handles are initialized to their invalid sentinels.
    MappedFile() = default;

#if defined(_WIN32)
    /// Read-only source file handle kept alive to stabilize the mapped view.
    HANDLE file_handle_{INVALID_HANDLE_VALUE};
    /// Native file-mapping handle owning the address-space view.
    HANDLE mapping_handle_{};
#else
    /// Read-only source file descriptor retained until the mapped view is released.
    int file_descriptor_{-1};
#endif
    /// Base address of the immutable mapping, or null for an empty source file.
    const Byte* view_{};
    /// Exact mapped file length, including overlay bytes outside the declared PE image.
    std::size_t size_{};
};

} // namespace detail

/// Identifies a failed translation between PE address spaces.
enum class AddressErrorCode {
    /// Translating the requested range would wrap the destination address representation.
    overflow,
    /// The address or requested extent lies outside the image described by SizeOfImage.
    outside_image,
    /// No header or section mapping owns the requested address or complete range.
    unmapped,
    /// The RVA belongs to loaded virtual memory but has no corresponding bytes in the file.
    not_file_backed,
};

/// Describes why an RVA, VA, or file offset cannot be translated.
struct AddressError {
    /// Reason the checked address-space conversion failed.
    AddressErrorCode code{};
    /// Input address supplied to the failed conversion, interpreted in that operation's source space.
    Va address{};
    /// Requested byte extent, used to report whole-range conversions as well as single-address failures.
    std::uint64_t size{};
    /// Diagnostic explaining the rejected mapping or arithmetic condition.
    std::string message;
};

/// Describes why an image-memory read could not be completed.
enum class MemoryErrorCode {
    /// The requested length cannot fit a host allocation or address calculation.
    overflow,
    /// The range crosses a gap that is not mapped by the headers or any section.
    unmapped,
    /// The range falls outside SizeOfImage or is not a valid parsed resource payload.
    outside_image,
};

/// Carries a checked memory-access failure.
struct MemoryError {
    /// Reason the checked read or resource-payload copy could not be completed.
    MemoryErrorCode code{};
    /// Preferred virtual address requested by the caller, or the relevant RVA for resource membership failures.
    Va address{};
    /// Number of bytes requested; membership errors retain the resource leaf's declared payload size.
    std::uint64_t size{};
    /// Stable diagnostic; no partial byte buffer is returned when an operation fails.
    std::string message;
};

/// Owns a provider-backed byte window or borrows one from a loaded image.
///
/// PE files keep the current zero-copy behavior. Project-backed images return an owned bounded buffer so callers can
/// retain the window safely without holding a lock on SQLite or invalidating another concurrent read.
class MemoryWindow final {
public:
    /// Constructs an empty borrowed window.
    MemoryWindow() = default;

    /// Borrows bytes from a `LoadedPeImage` mapped buffer.
    /// @param bytes Immutable view whose owner outlives this window.
    explicit MemoryWindow(std::span<const Byte> bytes) : storage_{bytes} {}

    /// Takes ownership of bytes read from an external memory provider.
    /// @param bytes Complete bounded byte window returned by the provider.
    explicit MemoryWindow(std::vector<Byte> bytes) : storage_{std::move(bytes)} {}

    /// Returns the immutable byte view represented by this window.
    [[nodiscard]] std::span<const Byte> span() const noexcept {
        if (const auto* borrowed = std::get_if<std::span<const Byte>>(&storage_))
            return *borrowed;
        return std::get<std::vector<Byte>>(storage_);
    }

    /// Returns the first byte, or null for an empty window.
    [[nodiscard]] const Byte* data() const noexcept {
        return span().data();
    }

    /// Returns the number of available bytes.
    [[nodiscard]] std::size_t size() const noexcept {
        return span().size();
    }

    /// Reports whether the window contains no bytes.
    [[nodiscard]] bool empty() const noexcept {
        return span().empty();
    }

    /// Returns the first byte iterator.
    [[nodiscard]] auto begin() const noexcept {
        return span().begin();
    }

    /// Returns the end byte iterator.
    [[nodiscard]] auto end() const noexcept {
        return span().end();
    }

    /// Returns the first `count` bytes as a view into this window.
    [[nodiscard]] std::span<const Byte> first(std::size_t count) const noexcept {
        return span().first(count);
    }

    /// Returns the last `count` bytes as a view into this window.
    [[nodiscard]] std::span<const Byte> last(std::size_t count) const noexcept {
        return span().last(count);
    }

    /// Returns a subwindow view into this window.
    [[nodiscard]] std::span<const Byte> subspan(std::size_t offset, std::size_t count = std::dynamic_extent) const noexcept {
        return span().subspan(offset, count);
    }

    /// Returns the byte at the requested index.
    [[nodiscard]] const Byte& operator[](std::size_t index) const noexcept {
        return span()[index];
    }

    /// Allows existing span-based analyzer helpers to consume the window without copying.
    [[nodiscard]] operator std::span<const Byte>() const noexcept {
        return span();
    }

private:
    /// Borrowed image view or owned provider response, selected by the active alternative.
    std::variant<std::span<const Byte>, std::vector<Byte>> storage_;
};

/// Logs a failed checked memory read using only an error category, address, and bounded size bucket.
/// @param source Stable operation name that identifies the caller without including request content.
/// @param error Structured failure details; the diagnostic message is intentionally excluded.
void log_memory_failure(std::string_view source, const MemoryError& error);

/// Enumerates PE machine values while retaining unknown values in the raw header.
enum class Machine : std::uint16_t {
    /// No recognized architecture mapping; the exact unrecognized COFF value remains available in `machine_raw`.
    unknown = 0,
    /// Intel 386-compatible 32-bit instruction set (IMAGE_FILE_MACHINE_I386).
    i386 = 0x014c,
    /// AMD64 / x86-64 instruction set (IMAGE_FILE_MACHINE_AMD64).
    amd64 = 0x8664,
    /// ARM little-endian architecture (IMAGE_FILE_MACHINE_ARM).
    arm = 0x01c0,
    /// ARM Thumb-2 architecture (IMAGE_FILE_MACHINE_ARMNT).
    armnt = 0x01c4,
    /// ARM Thumb instruction-set target (IMAGE_FILE_MACHINE_THUMB).
    thumb = 0x01c2,
    /// 64-bit ARM architecture (IMAGE_FILE_MACHINE_ARM64).
    arm64 = 0xaa64,
    /// ARM64EC hybrid ABI image target (IMAGE_FILE_MACHINE_ARM64EC).
    arm64ec = 0xa641,
    /// ARM64X architecture with native and emulated code support (IMAGE_FILE_MACHINE_ARM64X).
    arm64x = 0xa64e,
    /// Intel Itanium architecture (IMAGE_FILE_MACHINE_IA64).
    ia64 = 0x0200,
    /// MIPS16 instruction-set variant (IMAGE_FILE_MACHINE_MIPS16).
    mips16 = 0x0266,
    /// MIPS architecture with hardware floating-point support (IMAGE_FILE_MACHINE_MIPSFPU).
    mipsfpu = 0x0366,
    /// MIPS16 architecture with floating-point support (IMAGE_FILE_MACHINE_MIPSFPU16).
    mipsfpu16 = 0x0466,
    /// PowerPC architecture (IMAGE_FILE_MACHINE_POWERPC).
    powerpc = 0x01f0,
    /// PowerPC architecture with floating-point support (IMAGE_FILE_MACHINE_POWERPCFP).
    powerpcfp = 0x01f1,
    /// Hitachi SuperH-3 architecture (IMAGE_FILE_MACHINE_SH3).
    sh3 = 0x01a2,
    /// Hitachi SuperH-4 architecture (IMAGE_FILE_MACHINE_SH4).
    sh4 = 0x01a6,
    /// EFI Byte Code instruction set (IMAGE_FILE_MACHINE_EBC).
    ebc = 0x0ebc,
    /// 32-bit RISC-V target (IMAGE_FILE_MACHINE_RISCV32).
    riscv32 = 0x5032,
    /// 64-bit RISC-V target (IMAGE_FILE_MACHINE_RISCV64).
    riscv64 = 0x5064,
    /// 128-bit RISC-V target (IMAGE_FILE_MACHINE_RISCV128).
    riscv128 = 0x5128,
    /// 32-bit LoongArch target (IMAGE_FILE_MACHINE_LOONGARCH32).
    loongarch32 = 0x6232,
    /// 64-bit LoongArch target (IMAGE_FILE_MACHINE_LOONGARCH64).
    loongarch64 = 0x6264,
};

/// Returns the conventional architecture name for a PE machine value.
/// @param machine Recognized machine enum; `unknown` maps to a stable fallback label.
/// @return Static-lifetime display text suitable for diagnostics and architecture summaries.
[[nodiscard]] std::string_view machine_name(Machine machine) noexcept;

/// Enumerates the sixteen standard PE data-directory slots.
enum class DirectoryIndex : std::uint32_t {
    /// Exported symbols and their ordinal/name lookup tables.
    export_table = 0,
    /// Imported DLL descriptors and import-name/address thunks.
    import_table = 1,
    /// Hierarchical type/name/language resources and payload references.
    resource_table = 2,
    /// Architecture-specific exception and runtime-function data.
    exception_table = 3,
    /// Authenticode certificates stored by file offset outside normal image mapping.
    security = 4,
    /// Image-base relocation blocks used when an image is loaded away from its preferred base.
    base_relocation_table = 5,
    /// Debug records and separately located debug payloads such as CodeView data.
    debug = 6,
    /// Architecture-specific metadata whose format is not generally interpreted here.
    architecture = 7,
    /// Global-pointer metadata for architectures that define this slot.
    global_pointer = 8,
    /// Thread-local-storage template, index, and callback metadata.
    tls_table = 9,
    /// Versioned loader security and control-flow-guard configuration.
    load_config = 10,
    /// Bound import timestamps and precomputed forwarder references.
    bound_import = 11,
    /// Import address table slots used by the loader and linker.
    import_address_table = 12,
    /// Deferred imports resolved when a delay-loaded module is first used.
    delay_import = 13,
    /// CLR/COM descriptor identifying a managed image and its metadata.
    clr_runtime_header = 14,
    /// Reserved standard slot, retained for index fidelity but not interpreted here.
    reserved = 15,
};

/// Returns the Windows symbolic name for a directory index.
/// @param index Standard slot index; values outside the named set use the reserved fallback.
/// @return Static-lifetime Windows `IMAGE_DIRECTORY_ENTRY_*` spelling for display and diagnostics.
[[nodiscard]] std::string_view directory_name(DirectoryIndex index) noexcept;

/// Decodes the fixed IMAGE_DOS_HEADER fields without exposing file readers.
struct DosHeader {
    /// Required `MZ` signature used to establish that the input uses the DOS/PE container format.
    std::uint16_t e_magic{};
    /// Number of bytes in the last 512-byte DOS page, retained for complete legacy-header inspection.
    std::uint16_t e_cblp{};
    /// Number of 512-byte pages in the DOS image, including any partial final page.
    std::uint16_t e_cp{};
    /// Count of legacy DOS relocation entries; PE mapping does not apply these relocations.
    std::uint16_t e_crlc{};
    /// DOS header length in 16-byte paragraphs, used by the legacy DOS loader.
    std::uint16_t e_cparhdr{};
    /// Minimum extra memory requested by the DOS image, in paragraphs.
    std::uint16_t e_minalloc{};
    /// Maximum extra memory requested by the DOS image, in paragraphs.
    std::uint16_t e_maxalloc{};
    /// Initial DOS stack segment, retained although it does not describe the PE stack.
    std::uint16_t e_ss{};
    /// Initial DOS stack pointer, retained for faithful parsing of the legacy header.
    std::uint16_t e_sp{};
    /// Legacy DOS checksum; distinct from the PE optional-header checksum.
    std::uint16_t e_csum{};
    /// Initial DOS instruction pointer within the code segment.
    std::uint16_t e_ip{};
    /// Initial DOS code segment paired with `e_ip`.
    std::uint16_t e_cs{};
    /// File-relative location of the legacy DOS relocation table.
    std::uint16_t e_lfarlc{};
    /// DOS overlay number, preserved without assigning PE semantics.
    std::uint16_t e_ovno{};
    /// Reserved DOS words preserved verbatim rather than interpreted as PE fields.
    std::uint16_t e_res[4]{};
    /// OEM identifier supplied by a DOS producer, if present.
    std::uint16_t e_oemid{};
    /// OEM-specific value paired with `e_oemid`.
    std::uint16_t e_oeminfo{};
    /// Additional reserved DOS words retained for complete header decoding.
    std::uint16_t e_res2[10]{};
    /// File-relative location of the NT signature; it is range-checked before any NT-header access.
    std::uint32_t e_lfanew{};
};

/// Represents one decoded record from the XOR-protected Microsoft Rich header.
struct RichRecord {
    /// Packed compiler/product identity recovered by XOR-decoding this Rich record.
    std::uint32_t comp_id{};
    /// Upper 16-bit product identifier portion of `comp_id`, exposed for grouping toolchain records.
    std::uint16_t product_id{};
    /// Lower 16-bit build number paired with the decoded product identifier.
    std::uint16_t build{};
    /// Object count attributed to this product/build by the compiler metadata.
    std::uint32_t object_count{};
};

/// Represents the optional Rich header found between the DOS stub and NT header.
struct RichHeader {
    /// File-relative start of the full Rich region, including its markers.
    FileOffset offset{};
    /// Encoded byte extent of the region retained from between the DOS stub and NT headers.
    std::uint32_t size{};
    /// XOR key stored in the decoded DanS marker and required to interpret record words.
    std::uint32_t mask{};
    /// Decoded compiler records in their original on-disk order.
    std::vector<RichRecord> records;
};

/// Decodes the fixed 20-byte IMAGE_FILE_HEADER fields.
struct CoffHeader {
    /// Exact COFF machine value, including architectures not represented by the public enum.
    std::uint16_t machine_raw{};
    /// Recognized architecture mapping; unknown raw values remain recoverable from `machine_raw`.
    Machine machine{Machine::unknown};
    /// Number of section headers following the optional header.
    std::uint16_t number_of_sections{};
    /// Raw producer timestamp; the parser does not infer timezone or wall-clock meaning.
    std::uint32_t time_date_stamp{};
    /// File offset of the optional COFF symbol table; zero indicates that no table is declared.
    std::uint32_t pointer_to_symbol_table{};
    /// Number of 18-byte symbol records, including auxiliary records counted by the COFF format.
    std::uint32_t number_of_symbols{};
    /// Declared optional-header byte count used to constrain all optional-field reads.
    std::uint16_t size_of_optional_header{};
    /// Raw IMAGE_FILE_HEADER characteristic bits preserved for higher-level interpretation.
    std::uint16_t characteristics{};
    /// File offset at which this fixed IMAGE_FILE_HEADER begins, for source correlation.
    FileOffset file_offset{};
};

/// Describes one RVA/size pair from the optional-header data-directory array.
struct DataDirectory {
    /// Interpreted standard slot; indexes outside the known range are represented as `reserved`.
    DirectoryIndex index{DirectoryIndex::reserved};
    /// Original numeric slot, retained even when no named `DirectoryIndex` value exists.
    std::uint32_t index_raw{};
    /// Encoded address: an RVA for ordinary slots and a file offset for the security slot.
    Rva rva{};
    /// Declared payload extent; a zero size is preserved as an empty slot and is not traversed.
    std::uint32_t size{};
    /// Marks the security-directory exception, whose address field is file-relative by PE specification.
    bool address_is_file_offset{};
    /// Resolved file location when the directory begins in file-backed bytes; absent means unresolved or virtual-only.
    std::optional<FileOffset> file_offset;
};

/// Represents the ASCII payload of IMAGE_DIRECTORY_ENTRY_ARCHITECTURE.
struct ArchitectureDirectory {
    /// RVA declared by IMAGE_DIRECTORY_ENTRY_ARCHITECTURE.
    Rva rva{};
    /// Declared directory extent, retained after the parser confirms that the full range is file-backed.
    std::uint32_t size{};
    /// ASCII text up to the first NUL with trailing control/space bytes trimmed; raw bytes remain in the image.
    std::string copyright;
    /// File location of the first payload byte when the RVA is file-backed.
    std::optional<FileOffset> file_offset;
};

/// Represents the validated RVA stored by IMAGE_DIRECTORY_ENTRY_GLOBALPTR.
struct GlobalPointerDirectory {
    /// Directory RVA validated against the declared image extent.
    Rva rva{};
    /// Declared slot size retained even though the global-pointer record has no table to traverse.
    std::uint32_t size{};
    /// Preferred VA formed from ImageBase and `rva` only after checked addition succeeds.
    Va global_pointer_va{};
    /// File location corresponding to the RVA when the byte is physically present in the input.
    std::optional<FileOffset> file_offset;
};

/// Decodes PE32 and PE32+ optional headers while preserving directory values.
struct OptionalHeader {
    /// PE32 (`0x10b`) or PE32+ (`0x20b`) discriminator that selects width-dependent offsets and fields.
    std::uint16_t magic{};
    /// True for PE32+, whose image, stack, and heap addresses are 64-bit and which omits BaseOfData.
    bool pe32_plus{};
    /// Major linker-version component reported by the producer.
    std::uint8_t major_linker_version{};
    /// Minor linker-version component paired with `major_linker_version`.
    std::uint8_t minor_linker_version{};
    /// Aggregate code-section size reported in the optional header; section records remain authoritative for mapping.
    std::uint32_t size_of_code{};
    /// Aggregate initialized-data size reported by the producer.
    std::uint32_t size_of_initialized_data{};
    /// Aggregate uninitialized-data size reported by the producer.
    std::uint32_t size_of_uninitialized_data{};
    /// Entry-point RVA; zero is preserved as “no entry point” and is converted to a VA only on request.
    Rva address_of_entry_point{};
    /// RVA of the first code section, independent of the entry-point RVA.
    Rva base_of_code{};
    /// PE32-only base of initialized data; absent in PE32+ because that field is not encoded there.
    std::optional<Rva> base_of_data;
    /// Preferred load address used for checked address translation, not a process's relocated runtime base.
    Va image_base{};
    /// In-memory section alignment used when deriving aligned virtual section placement.
    std::uint32_t section_alignment{};
    /// On-disk alignment of headers and raw section data, checked separately from `section_alignment`.
    std::uint32_t file_alignment{};
    /// Minimum required operating-system major version.
    std::uint16_t major_operating_system_version{};
    /// Minimum required operating-system minor version.
    std::uint16_t minor_operating_system_version{};
    /// Producer-assigned image version major component.
    std::uint16_t major_image_version{};
    /// Producer-assigned image version minor component.
    std::uint16_t minor_image_version{};
    /// Minimum subsystem major version required by the image.
    std::uint16_t major_subsystem_version{};
    /// Minimum subsystem minor version required by the image.
    std::uint16_t minor_subsystem_version{};
    /// Reserved Win32 version value preserved verbatim; this parser does not attach loader behavior to it.
    std::uint32_t win32_version_value{};
    /// Total mapped-image bound; validated section and directory ranges may not exceed this extent.
    std::uint32_t size_of_image{};
    /// Header bytes copied at RVA zero when constructing the in-memory image.
    std::uint32_t size_of_headers{};
    /// Optional-header checksum retained verbatim; checksum verification is outside this module's contract.
    std::uint32_t check_sum{};
    /// Subsystem identifier describing the Windows environment expected to launch the image.
    std::uint16_t subsystem{};
    /// Raw DLL/loader capability flags exposed for higher-level interpretation.
    std::uint16_t dll_characteristics{};
    /// Preferred stack reservation size, widened during decoding without changing its encoded meaning.
    std::uint64_t size_of_stack_reserve{};
    /// Initial stack commit size, distinct from the maximum reserved stack extent.
    std::uint64_t size_of_stack_commit{};
    /// Preferred heap reservation size requested by the image.
    std::uint64_t size_of_heap_reserve{};
    /// Initial heap commit size, distinct from the maximum reserved heap extent.
    std::uint64_t size_of_heap_commit{};
    /// Legacy loader flags retained for format fidelity even though current loaders generally ignore them.
    std::uint32_t loader_flags{};
    /// Producer-declared slot count; parsing rejects the header if this count exceeds its stored directory capacity.
    std::uint32_t number_of_rva_and_sizes{};
    /// Directory slots whose full records fit in the declared header, retained in encoded order.
    std::vector<DataDirectory> data_directories;
    /// File offset where this optional header begins, used to keep reads inside the declared record.
    FileOffset file_offset{};
    /// Declared record length; a read may not consume trailing section-table bytes beyond this boundary.
    std::uint16_t declared_size{};
};

/// Represents section permission and image characteristics bits.
namespace section_characteristics {
/// Indicates that the linker omitted alignment padding from this section's raw data.
inline constexpr std::uint32_t type_no_pad = 0x00000008;
/// Marks content that contains executable code according to the COFF section flags.
inline constexpr std::uint32_t contains_code = 0x00000020;
/// Marks content initialized from bytes stored in the file.
inline constexpr std::uint32_t contains_initialized_data = 0x00000040;
/// Marks content whose memory is allocated but initialized to zero rather than copied from the file.
inline constexpr std::uint32_t contains_uninitialized_data = 0x00000080;
/// Marks a section that may be discarded after the loader no longer needs it.
inline constexpr std::uint32_t memory_discardable = 0x02000000;
/// Marks a section whose memory should not be cached by the platform.
inline constexpr std::uint32_t memory_not_cached = 0x04000000;
/// Marks a section whose memory should not be paged out by the platform.
inline constexpr std::uint32_t memory_not_paged = 0x08000000;
/// Marks a section intended to be shared between processes.
inline constexpr std::uint32_t memory_shared = 0x10000000;
/// Grants execute permission in the loaded-memory view derived from section characteristics.
inline constexpr std::uint32_t memory_execute = 0x20000000;
/// Grants read permission in the loaded-memory view derived from section characteristics.
inline constexpr std::uint32_t memory_read = 0x40000000;
/// Grants write permission in the loaded-memory view derived from section characteristics.
inline constexpr std::uint32_t memory_write = 0x80000000;
} // namespace section_characteristics

/// Represents one IMAGE_SECTION_HEADER and both its memory-block and aligned virtual extents.
struct Section {
    /// Decoded display name, including long names resolved through the COFF string table when available.
    std::string name;
    /// Unrounded virtual content size from IMAGE_SECTION_HEADER; it may differ from the aligned loaded extent.
    std::uint32_t virtual_size{};
    /// Original section RVA as encoded in the file's section table.
    Rva virtual_address{};
    /// SectionAlignment-rounded RVA used for mapped-image placement and RVA translation.
    Rva aligned_virtual_address{};
    /// Declared raw-data byte count; raw padding can make it larger than the meaningful virtual content.
    std::uint32_t raw_size{};
    /// Portion of raw data that is both present in the file and admitted into the mapped virtual extent.
    std::uint32_t file_backed_size{};
    /// File-relative beginning of section raw data, retained even when the range is empty.
    FileOffset raw_offset{};
    /// File offset of the COFF relocation table associated with this section, if supplied by the producer.
    std::uint32_t pointer_to_relocations{};
    /// File offset of the legacy line-number table associated with this section.
    std::uint32_t pointer_to_line_numbers{};
    /// Number of COFF relocation records referenced by `pointer_to_relocations`.
    std::uint16_t number_of_relocations{};
    /// Number of legacy line-number records referenced by `pointer_to_line_numbers`.
    std::uint16_t number_of_line_numbers{};
    /// Raw permission/content flags; mapping derives effective read/write/execute permissions from these bits.
    std::uint32_t characteristics{};
    /// Mapped section length, matching the loader's exposed memory-block extent and controlling readable bytes.
    std::uint32_t loaded_size{};
    /// SectionAlignment-rounded extent used for overlap checks; its final padding may extend past SizeOfImage.
    std::uint32_t virtual_extent{};
    /// Zero-based section-table position, retained so region metadata can point back to its source record.
    std::size_t index{};
};

/// Describes a loaded image range and its effective permissions.
struct MemoryRegion {
    /// Region label (`headers` or the decoded section name) used for diagnostics and inspection.
    std::string name;
    /// Preferred virtual address at which this complete header/section region begins.
    Va start{};
    /// Number of mapped bytes owned by this region; end calculations are performed with checked range logic.
    std::uint64_t size{};
    /// Effective read permission derived from the header role or section characteristics.
    bool readable{};
    /// Effective write permission derived from section characteristics.
    bool writable{};
    /// Effective execute permission derived from section characteristics.
    bool executable{};
    /// True for every region emitted by the current mapper; it does not promise that every byte came from disk, so
    /// inspect the associated Section.file_backed_size when physical backing matters.
    bool initialized{};
    /// Distinguishes the header mapping from sections, which can affect inspection and address attribution.
    bool headers{};
    /// Section-table index for a section region; absent for the headers region.
    std::optional<std::size_t> section_index;
};

/// Represents one imported symbol and both thunk locations.
struct ImportedSymbol {
    /// Decoded import name; ordinal imports use an empty name and carry their identifier in `ordinal`.
    std::string name;
    /// Ordinal requested directly by the importing image, present only when the thunk uses ordinal encoding.
    std::optional<std::uint16_t> ordinal;
    /// Hint from the IMAGE_IMPORT_BY_NAME record; advisory to the loader and meaningful only for named imports.
    std::uint16_t hint{};
    /// Records whether the source thunk was ordinal-encoded so zero-valued hint/name fields are not ambiguous.
    bool imported_by_ordinal{};
    /// RVA of the lookup thunk in the import-name table (INT/OriginalFirstThunk).
    Rva int_slot_rva{};
    /// RVA of the corresponding destination thunk in the import address table.
    Rva iat_slot_rva{};
    /// Preferred VA corresponding to `iat_slot_rva`, computed with checked image-base addition.
    Va iat_slot_va{};
    /// File offset of the IAT slot's first byte when that RVA maps to raw data; absent for zero-filled virtual storage.
    std::optional<FileOffset> iat_slot_file_offset;
    /// Raw pointer-width value read from the lookup thunk before interpreting name/ordinal flag bits.
    std::uint64_t thunk_value{};
    /// RVA of IMAGE_IMPORT_BY_NAME for a named import; absent when encoded by ordinal.
    std::optional<Rva> import_by_name_rva;
    /// File offset of the import-name record's first byte when that RVA maps to raw data.
    std::optional<FileOffset> import_by_name_file_offset;
};

/// Represents one raw slot in the import address table directory.
struct IatEntry {
    /// RVA of this pointer-sized slot within the mapped image.
    Rva slot_rva{};
    /// Preferred VA corresponding to `slot_rva` after checked base addition.
    Va slot_va{};
    /// File location of the raw slot if the slot has on-disk bytes.
    std::optional<FileOffset> file_offset;
    /// Raw pointer-width slot value, retained independently from symbol-name interpretation.
    std::uint64_t value{};
};

/// Represents one IMAGE_IMPORT_DESCRIPTOR and all decoded thunk entries.
struct ImportDescriptor {
    /// DLL/module name decoded from the descriptor's name RVA.
    std::string dll_name;
    /// RVA of the null-terminated DLL name string.
    Rva name_rva{};
    /// File location of the DLL name when its string is file-backed.
    std::optional<FileOffset> name_file_offset;
    /// RVA of the import lookup table; zero permits use of `first_thunk_rva` as the lookup table.
    Rva original_first_thunk_rva{};
    /// RVA of the import address table that will hold resolved module addresses.
    Rva first_thunk_rva{};
    /// Binding timestamp from the descriptor; zero or the format's special value indicates unbound metadata.
    std::uint32_t time_date_stamp{};
    /// Forwarder-chain marker retained from the descriptor for compatibility and inspection.
    std::uint32_t forwarder_chain{};
    /// True when descriptor metadata indicates binding was applied to the import table.
    bool bound{};
    /// Decoded symbols in thunk-table order, preserving correspondence between lookup and destination slots.
    std::vector<ImportedSymbol> symbols;
};

/// Represents IMAGE_EXPORT_DIRECTORY header fields.
struct ExportDirectory {
    /// Reserved characteristics word copied from IMAGE_EXPORT_DIRECTORY.
    std::uint32_t characteristics{};
    /// Raw producer timestamp; no timezone or wall-clock interpretation is applied.
    std::uint32_t time_date_stamp{};
    /// Export-directory format major version.
    std::uint16_t major_version{};
    /// Export-directory format minor version.
    std::uint16_t minor_version{};
    /// RVA of the DLL/export module name string.
    Rva name_rva{};
    /// Decoded DLL/export module name associated with the tables.
    std::string name;
    /// Base subtracted/added when mapping zero-based EAT indexes to public ordinals.
    std::uint32_t ordinal_base{};
    /// Number of address-table entries, including unnamed exports and empty slots.
    std::uint32_t number_of_functions{};
    /// Number of name-pointer entries; may be smaller than the function count.
    std::uint32_t number_of_names{};
    /// RVA of the Export Address Table containing function RVAs or forwarder strings.
    Rva address_of_functions_rva{};
    /// RVA of the name-pointer table containing RVAs of exported names.
    Rva address_of_names_rva{};
    /// RVA of the ordinal-index table pairing each name with an EAT index.
    Rva address_of_name_ordinals_rva{};
    /// File offset of the first address-table byte when its starting RVA maps to raw data.
    std::optional<FileOffset> address_of_functions_file_offset;
    /// File offset of the first name-pointer byte when its starting RVA maps to raw data.
    std::optional<FileOffset> address_of_names_file_offset;
    /// File offset of the first name-ordinal byte when its starting RVA maps to raw data.
    std::optional<FileOffset> address_of_name_ordinals_file_offset;
};

/// Represents one named or ordinal-only exported function.
struct ExportedSymbol {
    /// Public export ordinal after adding the directory's ordinal base to its EAT index.
    std::uint32_t ordinal{};
    /// Exported name when a name-pointer entry refers to this function; absent for ordinal-only exports.
    std::optional<std::string> name;
    /// Target RVA from the EAT; for a forwarder this points inside the export directory to its forwarder string.
    Rva address_rva{};
    /// Preferred VA form of the EAT target, including the VA of a forwarder string; `address_rva` remains the RVA form.
    Va address_va{};
    /// File offset of the target's first byte when its RVA maps to raw data.
    std::optional<FileOffset> file_offset;
    /// True when the EAT target lies within the export directory and therefore names another module/symbol.
    bool forwarded{};
    /// Parsed forwarder expression (module and symbol/ordinal) for an entry marked `forwarded`.
    std::optional<std::string> forwarder;
};

/// Represents one IMAGE_BASE_RELOCATION block entry.
struct RelocationEntry {
    /// Original 16-bit type/offset word, preserved so architecture-specific encodings remain inspectable.
    std::uint16_t raw_value{};
    /// High four bits of the word, identifying the relocation operation for the target machine.
    std::uint16_t type{};
    /// Low twelve bits of the word, added to the block page RVA to locate the relocation target.
    std::uint16_t offset{};
    /// Validated target RVA formed from the block page and entry offset.
    Rva target_rva{};
    /// Preferred VA corresponding to `target_rva`, if the image-base addition is representable.
    Va target_va{};
    /// File offset of target bytes when present in raw data; a virtual-only target has no file location.
    std::optional<FileOffset> target_file_offset;
};

/// Represents one IMAGE_BASE_RELOCATION block.
struct RelocationBlock {
    /// RVA of the 4 KiB image page to which this block's 12-bit entry offsets are relative.
    Rva page_rva{};
    /// Encoded block extent, including the page RVA and size fields as well as all entries.
    std::uint32_t block_size{};
    /// File offset of the block header's first byte when that RVA maps to raw data.
    std::optional<FileOffset> file_offset;
    /// Decoded entries in source order; architecture-specific type values are preserved without applying fixes.
    std::vector<RelocationEntry> entries;
};

/// Enumerates standard IMAGE_DEBUG_TYPE values without rejecting extensions.
enum class DebugType : std::uint32_t {
    /// Unrecognized value or a record kind not modeled by this module.
    unknown = 0,
    /// COFF symbol and line-number debug information.
    coff = 1,
    /// CodeView debug data, commonly an NBxx or RSDS record.
    code_view = 2,
    /// Frame Pointer Omission optimization metadata.
    fpo = 3,
    /// Miscellaneous debug information such as an executable image name.
    misc = 4,
    /// Exception/debug information used by legacy toolchains.
    exception = 5,
    /// Fixup information used by legacy toolchains.
    fixup = 6,
    /// OMAP mapping from optimized addresses back to source addresses.
    omap_to_src = 7,
    /// OMAP mapping from source addresses to optimized addresses.
    omap_from_src = 8,
    /// Borland-specific debug information.
    borland = 9,
    /// Reserved debug type value retained for raw-value compatibility.
    reserved10 = 10,
    /// CLSID-associated debug payload.
    clsid = 11,
};

/// Represents decoded CodeView payload when a debug entry contains one.
struct CodeViewInfo {
    /// Exact four-byte CodeView signature identifying the payload variant (for example `RSDS` or `NB10`).
    std::string signature;
    /// Identifier bytes carried by the CodeView record; for RSDS these are the GUID bytes.
    std::vector<Byte> identifier;
    /// CodeView age/generation value paired with the identifier for symbol-file matching.
    std::uint32_t age{};
    /// Null-terminated PDB path decoded from the record, retained as metadata rather than opened by this parser.
    std::string path;
    /// True only when the payload signature, declared size, and required fields passed the decoder's checks.
    bool valid{};
};

/// Represents one IMAGE_DEBUG_DIRECTORY record and its raw payload location.
struct DebugDirectoryEntry {
    /// Characteristics word retained from the fixed debug-directory record.
    std::uint32_t characteristics{};
    /// Raw producer timestamp without timezone interpretation.
    std::uint32_t time_date_stamp{};
    /// Debug-record format major version.
    std::uint16_t major_version{};
    /// Debug-record format minor version.
    std::uint16_t minor_version{};
    /// Original numeric debug type, retained even when it is outside the known enum.
    std::uint32_t type_raw{};
    /// Recognized debug kind, with unknown numeric extensions represented by `unknown`.
    DebugType type{DebugType::unknown};
    /// Payload byte count that bounds reads at the selected raw-data location.
    std::uint32_t size_of_data{};
    /// Image-relative payload address, which can be zero when the payload is only file-offset-addressable.
    Rva address_of_raw_data{};
    /// File-relative payload pointer from the record, preserved alongside its independent RVA.
    std::uint32_t pointer_to_raw_data{};
    /// Validated file location selected for payload access, if the declared range exists in the file.
    std::optional<FileOffset> data_file_offset;
    /// Decoded CodeView fields when the type and payload are recognized and structurally valid.
    std::optional<CodeViewInfo> code_view;
};

/// Identifies the parent runtime-function row named by an AMD64 UNW_FLAG_CHAININFO record.
struct ChainedRuntimeFunction {
    /// First RVA covered by the parent runtime-function entry.
    Rva begin_rva{};
    /// One-past-last RVA covered by the parent runtime-function entry.
    Rva end_rva{};
    /// RVA of the parent's unwind metadata, retained to validate exact table-row identity.
    Rva unwind_info_rva{};
};

/// Represents one x64/ARM64 or x86 runtime-function table row.
struct RuntimeFunction {
    /// First RVA covered by this runtime-function entry.
    Rva begin_rva{};
    /// One-past-last RVA when the row format stores a range; packed ARM rows omit an end and retain `begin_rva` here.
    Rva end_rva{};
    /// RVA of unwind metadata for table formats that store an external unwind record.
    Rva unwind_info_rva{};
    /// Preferred VA corresponding to the function start RVA.
    Va begin_va{};
    /// Preferred VA for `end_rva`; packed ARM rows use the start value because their record has no end field.
    Va end_va{};
    /// Preferred VA of the external unwind record when the architecture uses one.
    Va unwind_info_va{};
    /// File location of external unwind bytes when the record is file-backed.
    std::optional<FileOffset> unwind_info_file_offset;
    /// Packed unwind word for formats such as ARM64 that encode unwind operations in the table row itself.
    std::optional<std::uint32_t> packed_unwind_data;
    /// Parent row referenced by AMD64 UNW_FLAG_CHAININFO; chained rows are code fragments, not new function entries.
    std::optional<ChainedRuntimeFunction> chained_function;
};

/// Represents IMAGE_TLS_DIRECTORY32/64 and decoded callback addresses.
struct TlsDirectory {
    /// Preferred VA of the first byte in the TLS template copied for each thread; zero denotes no template start.
    Va start_address_of_raw_data{};
    /// Preferred VA one past the last byte in the TLS template.
    Va end_address_of_raw_data{};
    /// Preferred VA of the loader-managed TLS index slot.
    Va address_of_index{};
    /// Preferred VA of the null-terminated callback-pointer array, if callbacks are declared.
    Va address_of_callbacks{};
    /// Additional per-thread zero-fill bytes appended after the initialized template.
    std::uint32_t size_of_zero_fill{};
    /// Raw architecture/format flags associated with the TLS directory.
    std::uint32_t characteristics{};
    /// Callback pointer values read in array order, excluding the terminator; the targets are not resolved here.
    std::vector<Va> callback_addresses;
};

/// Represents fields shared by PE32 and PE32+ load-config records.
struct LoadConfigDirectory {
    /// Record size claimed by the image, which determines which versioned fields are logically present.
    std::uint32_t size{};
    /// Maximum record prefix permitted by the declared record size and directory size; each field still requires mapped
    /// bytes.
    std::uint32_t available_size{};
    /// Raw load-config timestamp.
    std::uint32_t time_date_stamp{};
    /// Load-config format major version.
    std::uint16_t major_version{};
    /// Load-config format minor version.
    std::uint16_t minor_version{};
    /// Default timeout for critical-section initialization in older load-config formats.
    std::uint32_t critical_section_default_timeout{};
    /// VA of the compiler security cookie used to detect stack corruption.
    Va security_cookie{};
    /// VA of the legacy SafeSEH handler table.
    Va se_handler_table{};
    /// Number of entries in the legacy SafeSEH table.
    Va se_handler_count{};
    /// VA of the Control Flow Guard check routine pointer slot.
    Va guard_cf_check_function_pointer{};
    /// VA of the Control Flow Guard dispatch routine pointer slot.
    Va guard_cf_dispatch_function_pointer{};
    /// VA of the Guard CF function table used to validate indirect call targets.
    Va guard_cf_function_table{};
    /// Number of records in the Guard CF function table.
    Va guard_cf_function_count{};
    /// Raw flags describing Guard CF table entry encoding and enabled protections.
    std::uint32_t guard_flags{};
    /// VA of the table listing IAT entries whose addresses are taken by code.
    Va guard_address_taken_iat_entry_table{};
    /// Number of records in the address-taken IAT table.
    Va guard_address_taken_iat_entry_count{};
    /// VA of the table listing legal long-jump targets for control-flow validation.
    Va guard_long_jump_target_table{};
    /// Number of entries in the long-jump target table.
    Va guard_long_jump_target_count{};
    /// VA of CHPE metadata describing hybrid x86/ARM64 code in applicable images.
    Va chpe_metadata_pointer{};
    /// VA of ARM64EC metadata used to describe hybrid ABI mappings.
    Va arm64ec_metadata_pointer{};
    /// VA of the Guard RF failure routine.
    Va guard_rf_failure_routine{};
    /// VA of the pointer slot that selects the Guard RF failure routine.
    Va guard_rf_failure_routine_function_pointer{};
    /// VA of the Guard RF stack-pointer verification routine pointer slot.
    Va guard_rf_verify_stack_pointer_function_pointer{};
    /// VA of the dynamic-value relocation table used by newer loader relocation schemes.
    Va dynamic_value_reloc_table{};
    /// Offset within the image of the dynamic-value relocation table when that field is present.
    std::uint32_t dynamic_value_reloc_table_offset{};
    /// Section number associated with `dynamic_value_reloc_table_offset` in the encoded format.
    std::uint16_t dynamic_value_reloc_table_section{};
    /// Bounded raw record bytes retained so consumers can inspect versioned fields this model does not decode.
    std::vector<Byte> raw_bytes;
};

/// Identifies a resource path component by numeric ID or UTF-16 name.
struct ResourceIdentifier {
    /// Selects whether this path component is interpreted from `id` or from `name`.
    bool named{};
    /// Numeric resource ID, meaningful when `named` is false.
    std::uint32_t id{};
    /// UTF-8-decoded resource name, meaningful when `named` is true.
    std::string name;
};

/// Represents one IMAGE_RESOURCE_DATA_ENTRY and its type/name/language path.
struct ResourceLeaf {
    /// First-level resource kind component in the path from the resource-tree root.
    ResourceIdentifier type;
    /// Second-level resource name or ID component in the path.
    ResourceIdentifier name;
    /// Language component identifying the localized variant selected by this leaf.
    ResourceIdentifier language;
    /// RVA of the resource payload bytes; interpreted through the mapped image, not as a file offset.
    Rva data_rva{};
    /// Declared payload length; checked reads return exactly this many mapped bytes or an error.
    std::uint32_t size{};
    /// Windows code-page identifier supplied for the payload; it is retained without decoding the payload.
    std::uint32_t code_page{};
    /// Reserved IMAGE_RESOURCE_DATA_ENTRY value preserved for round-trip inspection.
    std::uint32_t reserved{};
    /// File offset when a nonempty payload is entirely file-backed; zero-length payloads have no resolved offset.
    std::optional<FileOffset> file_offset;
};

/// Represents the root metadata and all leaves of an RT resource tree.
struct ResourceDirectory {
    /// Reserved characteristics word from the root resource directory.
    std::uint32_t characteristics{};
    /// Raw creation timestamp for the directory tree.
    std::uint32_t time_date_stamp{};
    /// Resource-tree format major version.
    std::uint16_t major_version{};
    /// Resource-tree format minor version.
    std::uint16_t minor_version{};
    /// Number of name-keyed entries directly in the directory represented by this summary.
    std::uint16_t number_of_named_entries{};
    /// Number of numeric-ID entries directly in the directory represented by this summary.
    std::uint16_t number_of_id_entries{};
    /// Flattened data leaves discovered by bounded traversal; intermediate tree nodes are not exposed here.
    std::vector<ResourceLeaf> leaves;
};

/// Represents one WIN_CERTIFICATE record in the file-offset security directory.
struct SecurityCertificate {
    /// Record length including the fixed WIN_CERTIFICATE header but excluding inter-record alignment padding.
    std::uint32_t length{};
    /// Certificate-format revision, retained as encoded for signature consumers.
    std::uint16_t revision{};
    /// Certificate payload kind; the loader preserves unknown values without interpreting the bytes.
    std::uint16_t type{};
    /// File-relative start of the WIN_CERTIFICATE record; security data is not mapped as an RVA.
    FileOffset file_offset{};
    /// Payload bytes after the fixed header and before any alignment padding.
    std::vector<Byte> certificate_bytes;
};

/// Represents one IMAGE_BOUND_IMPORT_DESCRIPTOR and forwarder references.
struct BoundImport {
    /// Binding timestamp copied from the descriptor, used by loaders to detect stale binding metadata.
    std::uint32_t time_date_stamp{};
    /// Offset from the beginning of the bound-import directory to the module-name string.
    std::uint16_t module_name_offset{};
    /// Number of adjacent forwarder-reference records belonging to this descriptor.
    std::uint16_t number_of_forwarder_refs{};
    /// Decoded module name for the bound import.
    std::string module_name;
    /// Module names named by this import's forwarder references, retained in table order.
    std::vector<std::string> forwarder_modules;
};

/// Represents one IMAGE_DELAYLOAD_DESCRIPTOR and its decoded delay imports.
struct DelayImportDescriptor {
    /// Descriptor attribute flags; the RVA/VA interpretation bit controls conversion of encoded fields.
    std::uint32_t attributes{};
    /// DLL name used when resolving the deferred import.
    std::string dll_name;
    /// Address of the DLL-name string, normalized to an RVA after considering descriptor attributes.
    Rva name_rva{};
    /// RVA of the module-handle storage slot updated when the DLL is loaded.
    Rva module_handle_rva{};
    /// RVA of the delay IAT receiving resolved function addresses.
    Rva import_address_table_rva{};
    /// RVA of the import-name table supplying symbol names or ordinals.
    Rva import_name_table_rva{};
    /// RVA of the bound delay-IAT table, if prebinding data is present.
    Rva bound_import_address_table_rva{};
    /// RVA of the table used to restore unresolved delay-IAT entries after unloading.
    Rva unload_information_table_rva{};
    /// Timestamp associated with bound delay-import data.
    std::uint32_t time_date_stamp{};
    /// True when the descriptor encodes RVAs; false means legacy preferred VAs were normalized to RVAs.
    bool uses_rva{};
    /// Decoded delay-import symbols in thunk-table order.
    std::vector<ImportedSymbol> symbols;
};

/// Represents one IMAGE_COR20_HEADER for managed PE files.
struct ClrHeader {
    /// Declared number of bytes in IMAGE_COR20_HEADER, used to determine available fixed fields.
    std::uint32_t size{};
    /// Target CLR runtime major version.
    std::uint16_t major_runtime_version{};
    /// Target CLR runtime minor version.
    std::uint16_t minor_runtime_version{};
    /// RVA of the CLR metadata root.
    Rva metadata_rva{};
    /// Byte extent of the CLR metadata root.
    std::uint32_t metadata_size{};
    /// CLR flags, including the native-entry-point selection bit.
    std::uint32_t flags{};
    /// True when the entry-point field is a native RVA rather than a managed metadata token.
    bool entry_point_is_native{};
    /// Native RVA or managed metadata token selected by `entry_point_is_native`.
    std::uint32_t entry_point_token_or_rva{};
    /// RVA of managed resources embedded in the PE image.
    Rva resources_rva{};
    /// Byte extent of the managed-resource region.
    std::uint32_t resources_size{};
    /// RVA of the strong-name signature blob used to authenticate the managed assembly.
    Rva strong_name_signature_rva{};
    /// Byte extent of the strong-name signature blob.
    std::uint32_t strong_name_signature_size{};
    /// RVA of the optional code-manager table used by runtime support.
    Rva code_manager_table_rva{};
    /// Byte extent of the code-manager table.
    std::uint32_t code_manager_table_size{};
    /// RVA of the vtable-fixup table used to connect managed and native method slots.
    Rva vtable_fixups_rva{};
    /// Byte extent of the vtable-fixup table.
    std::uint32_t vtable_fixups_size{};
    /// RVA of native export-address-table jump thunks for managed methods.
    Rva export_address_table_jumps_rva{};
    /// Byte extent of the export-address-table jump region.
    std::uint32_t export_address_table_jumps_size{};
    /// RVA of a managed-native header such as native-image metadata.
    Rva managed_native_header_rva{};
    /// Byte extent of the managed-native header.
    std::uint32_t managed_native_header_size{};
};

/// Represents one COFF symbol table record when a PE contains one.
struct CoffSymbol {
    /// Short or string-table-resolved symbol name from the COFF record.
    std::string name;
    /// Section-relative value for ordinary section symbols, interpreted with `section_number`.
    std::uint32_t value{};
    /// One-based ordinary section number; zero denotes an undefined symbol and negative values are COFF special
    /// sections.
    std::int16_t section_number{};
    /// COFF derived/base type bits retained without applying language-specific type decoding.
    std::uint16_t type{};
    /// Raw storage-class code describing linkage and visibility.
    std::uint8_t storage_class{};
    /// Number of following auxiliary records that belong to this symbol table entry.
    std::uint8_t auxiliary_count{};
    /// File offset of the primary 18-byte record, not of its auxiliary records.
    FileOffset file_offset{};
};

/// Controls parser strictness and resource limits for attacker-controlled input.
struct LoadOptions {
    /// Decode an optional Microsoft Rich header between the DOS stub and NT signature.
    bool parse_rich_header{true};
    /// Traverse supported data directories after mapping; headers and the COFF symbol table remain parseable alone.
    bool parse_directories{true};
    /// Treat recoverable symbol/directory errors as fatal when true; false preserves the image and records diagnostics.
    bool strict{true};
    /// Maximum admitted SizeOfImage to prevent attacker-controlled sparse/huge allocations; default is 1 GiB.
    std::uint64_t maximum_image_size{1ULL << 30};
    /// Maximum number of table entries accepted by bounded directory/symbol decoders.
    std::uint32_t maximum_directory_entries{1U << 20};
    /// Maximum nested resource-directory depth; stops cyclic or pathologically deep trees.
    std::uint32_t maximum_resource_depth{32};
};

/// Owns or maps the source file, decoded PE metadata, and a zero-filled section-aware image view.
/// The value is move-only because its internal storage is unique; accessors expose immutable references/spans whose
/// lifetime ends when the image is moved from or destroyed. Large file loads retain a read-only mapping instead of a
/// complete source-byte heap copy. Address conversions use preferred ImageBase and checked RVA/file mappings; this
/// type describes imports and relocations but does not resolve or apply them.
class LoadedPeImage {
public:
    /// Reads a complete memory range from an authoritative external mapped-memory source.
    using MemoryReadHandler = std::function<std::expected<std::vector<Byte>, MemoryError>(Va, std::uint64_t)>;

    /// Holds every input byte, decoded header, parsed directory, and mapping behind immutable public accessors.
    /// The parser builds this aggregate before transferring it into an image, so callers never observe a partially
    /// initialized storage object; nested views returned by the image remain valid only while that image is alive.
    struct Storage {
        /// Owned copy for byte-span loads, which have no operating-system mapping owner.
        std::vector<Byte> file;
        /// Read-only file mapping retained for large file loads to avoid a duplicate full-file heap allocation.
        std::shared_ptr<const detail::MappedFile> mapped_source;
        /// Source filename retained as bounded process-local metadata for cache and diagnostic consumers.
        std::filesystem::path source_path;
        /// Decoded legacy header containing the validated NT-header offset.
        DosHeader dos;
        /// Optional Rich metadata; empty when absent or when its decoding option was disabled.
        std::optional<RichHeader> rich;
        /// Decoded COFF/file header, including raw machine identity and section count.
        CoffHeader coff;
        /// Decoded PE32/PE32+ values governing image layout and directory discovery.
        OptionalHeader optional;
        /// Validated section records in the same order as the on-disk section table.
        std::vector<Section> sections;
        /// Directory records physically declared by the optional header, including unsupported slots.
        std::vector<DataDirectory> directories;
        /// Parsed architecture-directory payload, if the corresponding slot is populated and accepted.
        std::optional<ArchitectureDirectory> architecture_directory;
        /// Parsed global-pointer slot after checked image-base translation, if present.
        std::optional<GlobalPointerDirectory> global_pointer_directory;
        /// Header and section regions that define valid virtual reads and effective permissions.
        std::vector<MemoryRegion> memory_regions;
        /// Indices into `memory_regions`, sorted by preferred virtual address for bounded hot-path lookups.
        std::vector<std::size_t> memory_region_indices_by_start;
        /// Zero-initialized image-sized buffer with headers and file-backed section bytes copied into their RVAs.
        std::vector<Byte> mapped_image;
        /// Optional immutable project-memory source used instead of `mapped_image` by analyzer reads.
        MemoryReadHandler memory_read_handler;
        /// Parsed ordinary imports with source lookup slots and destination IAT slots.
        std::vector<ImportDescriptor> imports;
        /// Raw entries from the standalone import-address-table directory.
        std::vector<IatEntry> iat_entries;
        /// Parsed export-directory header, absent when no export slot is declared.
        std::optional<ExportDirectory> exports;
        /// Expanded exports in EAT/ordinal order, including entries without names.
        std::vector<ExportedSymbol> exported_symbols;
        /// Relocation blocks and targets; the parser describes fixups but does not apply them.
        std::vector<RelocationBlock> relocations;
        /// Parsed debug-directory records and any recognized CodeView metadata.
        std::vector<DebugDirectoryEntry> debug_entries;
        /// Runtime-function rows decoded from the architecture's exception directory.
        std::vector<RuntimeFunction> exception_functions;
        /// Parsed TLS directory and callback values, if declared.
        std::optional<TlsDirectory> tls;
        /// Versioned load-config values plus their bounded original record bytes.
        std::optional<LoadConfigDirectory> load_config;
        /// Flattened resource leaves rooted at the image's resource directory.
        std::optional<ResourceDirectory> resources;
        /// Authenticode certificate records read from file offsets, not from the mapped image.
        std::vector<SecurityCertificate> certificates;
        /// Bound-import records and their forwarder module references.
        std::vector<BoundImport> bound_imports;
        /// Delay-import records and their independently decoded thunk lists.
        std::vector<DelayImportDescriptor> delay_imports;
        /// Parsed CLR header when a managed COM descriptor is present.
        std::optional<ClrHeader> clr_header;
        /// Primary COFF symbol records with auxiliary records skipped but counted during traversal.
        std::vector<CoffSymbol> coff_symbols;
        /// Completeness classification for this storage after enabled parsing stages finish.
        ParseStatus parse_status{ParseStatus::complete};
        /// Recoverable errors retained when strict mode is disabled; empty for a complete successful parse.
        std::vector<ParseError> parse_diagnostics;
    };

    /// Creates a valid empty storage owner used while the parser prepares a successful image.
    /// @post All accessors can be called, but parsed headers and collections have their default values.
    LoadedPeImage() : storage_(std::make_unique<Storage>()) {}

    /// Transfers the parsed storage without copying file or mapped-image bytes.
    /// @param other Image whose storage ownership is transferred; it is reset to an empty valid state afterward.
    /// @post This image owns the former storage and `other` remains destructible and queryable as an empty image.
    LoadedPeImage(LoadedPeImage&& other) noexcept : storage_(std::move(other.storage_)) {
        if (!other.storage_) {
            other.storage_ = std::make_unique<Storage>();
        }
    }

    /// Replaces this image's storage by transferring the source image's allocation.
    /// @param other Source image; self-assignment is accepted and leaves the existing storage intact.
    /// @return Reference to this image so move assignment can be chained.
    /// @post On a distinct source, this image owns the source data and the source is reset to an empty state.
    LoadedPeImage& operator=(LoadedPeImage&& other) noexcept {
        if (this != &other) {
            storage_ = std::move(other.storage_);
            if (!other.storage_) {
                other.storage_ = std::make_unique<Storage>();
            }
        }
        return *this;
    }

    /// Releases this image's owned input, parsed metadata, and mapped bytes.
    /// @post Borrowed references and spans previously returned by accessors are no longer valid.
    ~LoadedPeImage() = default;

    /// Takes ownership of storage assembled by the parser, substituting empty storage for a null pointer.
    /// @param storage Parser-created aggregate to own; it is moved and must not be relied on afterward.
    /// @post The image has a non-null storage owner, preserving the invariant used by all accessors.
    explicit LoadedPeImage(std::unique_ptr<Storage> storage)
        : storage_(storage ? std::move(storage) : std::make_unique<Storage>()) {}

    /// Prohibits copying because image ownership includes large byte buffers and stable borrowed views.
    LoadedPeImage(const LoadedPeImage&) = delete;
    /// Prohibits copy assignment so a loaded image has one unambiguous storage owner.
    LoadedPeImage& operator=(const LoadedPeImage&) = delete;

    /// Returns the decoded DOS header.
    [[nodiscard]] const DosHeader& dos_header() const noexcept {
        return storage_->dos;
    }

    /// Returns the optional Rich header, if one was found and requested.
    [[nodiscard]] const std::optional<RichHeader>& rich_header() const noexcept {
        return storage_->rich;
    }

    /// Returns the decoded COFF/file header.
    [[nodiscard]] const CoffHeader& coff_header() const noexcept {
        return storage_->coff;
    }

    /// Returns the decoded PE32 or PE32+ optional header.
    [[nodiscard]] const OptionalHeader& optional_header() const noexcept {
        return storage_->optional;
    }

    /// Returns section headers in file order.
    [[nodiscard]] const std::vector<Section>& sections() const noexcept {
        return storage_->sections;
    }

    /// Returns all directory slots represented by the optional header.
    [[nodiscard]] const std::vector<DataDirectory>& data_directories() const noexcept {
        return storage_->directories;
    }

    /// Returns the architecture-specific directory payload when present.
    [[nodiscard]] const std::optional<ArchitectureDirectory>& architecture_directory() const noexcept {
        return storage_->architecture_directory;
    }

    /// Returns the validated global-pointer directory when present.
    [[nodiscard]] const std::optional<GlobalPointerDirectory>& global_pointer_directory() const noexcept {
        return storage_->global_pointer_directory;
    }

    /// Returns section/header memory ranges created by image mapping.
    [[nodiscard]] const std::vector<MemoryRegion>& memory_regions() const noexcept {
        return storage_->memory_regions;
    }

    /// Binds an external mapped-memory source and optionally releases the parser's duplicate image byte buffer.
    /// @param handler Checked reader whose address view matches this image's preferred virtual addresses.
    /// @param release_mapped_image True to discard the loader's copy after parsing; metadata and raw-file bytes remain.
    void set_memory_read_handler(MemoryReadHandler handler, bool release_mapped_image = false) {
        storage_->memory_read_handler = std::move(handler);
        if (release_mapped_image)
            std::vector<Byte>{}.swap(storage_->mapped_image);
    }

    /// Replaces the PE parser's mapped-region catalog with a validated project snapshot.
    /// @param regions Project memory ranges in preferred virtual-address space.
    /// @return Success when every non-empty range is representable and the ranges do not overlap.
    /// @remarks This is intended for analyzer contexts whose bytes come from a project memory provider. PE headers,
    /// sections, and directories remain available as file-format metadata, while mapped/executable checks follow the
    /// persisted project model.
    [[nodiscard]] std::expected<void, std::string>
    set_memory_region_catalog(std::vector<MemoryRegion> regions) {
        std::ranges::sort(regions, {}, &MemoryRegion::start);
        for (std::size_t index{}; index < regions.size(); ++index) {
            const MemoryRegion& region = regions[index];
            if (region.size == 0U || region.size - 1U > std::numeric_limits<Va>::max() - region.start)
                return std::unexpected(std::string{"Project memory region is empty or overflows its address space"});
            if (index != 0U) {
                const MemoryRegion& previous = regions[index - 1U];
                const Va previous_end = previous.start + (previous.size - 1U);
                if (region.start <= previous_end)
                    return std::unexpected(std::string{"Project memory-region catalog contains overlapping ranges"});
            }
        }
        storage_->memory_regions = std::move(regions);
        storage_->memory_region_indices_by_start.resize(storage_->memory_regions.size());
        std::iota(storage_->memory_region_indices_by_start.begin(), storage_->memory_region_indices_by_start.end(),
                  std::size_t{});
        return {};
    }

    /// Reports whether mapped-memory reads currently use an external authoritative provider.
    [[nodiscard]] bool has_memory_read_handler() const noexcept {
        return static_cast<bool>(storage_->memory_read_handler);
    }

    /// Returns parsed import descriptors, or an empty vector when absent.
    [[nodiscard]] const std::vector<ImportDescriptor>& imports() const noexcept {
        return storage_->imports;
    }

    /// Returns every slot represented by IMAGE_DIRECTORY_ENTRY_IAT.
    [[nodiscard]] const std::vector<IatEntry>& iat_entries() const noexcept {
        return storage_->iat_entries;
    }

    /// Returns the parsed export directory, if present.
    [[nodiscard]] const std::optional<ExportDirectory>& exports() const noexcept {
        return storage_->exports;
    }

    /// Returns all exports indexed by ordinal, including unnamed entries.
    [[nodiscard]] const std::vector<ExportedSymbol>& exported_symbols() const noexcept {
        return storage_->exported_symbols;
    }

    /// Returns relocation blocks and their individual fixup entries.
    [[nodiscard]] const std::vector<RelocationBlock>& relocations() const noexcept {
        return storage_->relocations;
    }

    /// Returns parsed IMAGE_DEBUG_DIRECTORY entries.
    [[nodiscard]] const std::vector<DebugDirectoryEntry>& debug_entries() const noexcept {
        return storage_->debug_entries;
    }

    /// Returns decoded runtime-function entries from the exception directory.
    [[nodiscard]] const std::vector<RuntimeFunction>& exception_functions() const noexcept {
        return storage_->exception_functions;
    }

    /// Returns the parsed TLS directory, if present.
    [[nodiscard]] const std::optional<TlsDirectory>& tls() const noexcept {
        return storage_->tls;
    }

    /// Returns the parsed load-config directory, if present.
    [[nodiscard]] const std::optional<LoadConfigDirectory>& load_config() const noexcept {
        return storage_->load_config;
    }

    /// Returns the parsed resource tree, if present.
    [[nodiscard]] const std::optional<ResourceDirectory>& resources() const noexcept {
        return storage_->resources;
    }

    /// Returns Authenticode certificate records, if present.
    [[nodiscard]] const std::vector<SecurityCertificate>& certificates() const noexcept {
        return storage_->certificates;
    }

    /// Returns bound-import descriptors, if present.
    [[nodiscard]] const std::vector<BoundImport>& bound_imports() const noexcept {
        return storage_->bound_imports;
    }

    /// Returns delay-import descriptors, if present.
    [[nodiscard]] const std::vector<DelayImportDescriptor>& delay_imports() const noexcept {
        return storage_->delay_imports;
    }

    /// Returns the CLR header, if the PE has a COM descriptor.
    [[nodiscard]] const std::optional<ClrHeader>& clr_header() const noexcept {
        return storage_->clr_header;
    }

    /// Returns decoded COFF symbols when the file has a symbol table.
    [[nodiscard]] const std::vector<CoffSymbol>& coff_symbols() const noexcept {
        return storage_->coff_symbols;
    }

    /// Returns the completeness status, including non-strict directory failures.
    [[nodiscard]] ParseStatus parse_status() const noexcept {
        return storage_->parse_status;
    }

    /// Returns true when non-strict parsing skipped or incompletely decoded data.
    [[nodiscard]] bool is_partial() const noexcept {
        return storage_->parse_status == ParseStatus::partial;
    }

    /// Returns diagnostics recorded for failures tolerated by non-strict parsing.
    [[nodiscard]] const std::vector<ParseError>& parse_diagnostics() const noexcept {
        return storage_->parse_diagnostics;
    }

    /// Returns an immutable view of the original file bytes, backed by a mapping for large file loads.
    [[nodiscard]] std::span<const Byte> file_bytes() const noexcept {
        return storage_->mapped_source ? storage_->mapped_source->bytes() : std::span<const Byte>{storage_->file};
    }

    /// Returns the source filename when this image was loaded from a file.
    /// @return Empty path for byte-span loads; this local metadata is not emitted to telemetry.
    [[nodiscard]] const std::filesystem::path& source_path() const noexcept {
        return storage_->source_path;
    }

    /// Reports whether original source bytes are retained in a read-only file mapping.
    /// @return True for file loads at or above the mapping threshold; byte-span loads retain their owned copy.
    [[nodiscard]] bool source_file_mapped() const noexcept {
        return static_cast<bool>(storage_->mapped_source);
    }

    /// Returns the image size declared by the optional header.
    [[nodiscard]] std::uint32_t image_size() const noexcept {
        return storage_->optional.size_of_image;
    }

    /// Returns the preferred virtual address of IMAGE_OPTIONAL_HEADER.EntryPoint.
    ///
    /// The returned address is translated through the same checked image-base
    /// rules as every other RVA conversion and therefore cannot silently wrap.
    [[nodiscard]] std::expected<Va, AddressError> entry_point_va() const {
        return rva_to_va(storage_->optional.address_of_entry_point);
    }

    /// Finds the mapped region containing a complete virtual range.
    ///
    /// A copy is returned deliberately: callers cannot mutate loader-owned
    /// permissions or section metadata while traversing the image.
    /// @param address First preferred virtual address to test.
    /// @param size Number of bytes that must fit in one region; defaults to a point lookup.
    /// @return A value copy of the owning region, or empty when the range is unmapped or crosses its boundary.
    [[nodiscard]] std::optional<MemoryRegion> find_memory_region(Va address, std::uint64_t size = 1) const noexcept {
        if (size == 0U) {
            // Preserve the original first-match behavior for zero-length queries at touching region boundaries.
            for (const auto& region : storage_->memory_regions) {
                if (address < region.start) {
                    continue;
                }
                const auto offset = address - region.start;
                if (offset <= region.size) {
                    return region;
                }
            }
            return std::nullopt;
        }
        const auto region_index = memory_region_index_at(address);
        if (!region_index) {
            return std::nullopt;
        }
        const auto& region = storage_->memory_regions[*region_index];
        const auto offset = address - region.start;
        if (offset <= region.size && size <= region.size - offset) {
            return region;
        }
        return std::nullopt;
    }

    /// Reports whether an address belongs to any mapped header or section byte without copying region metadata.
    /// @param address Preferred VA to check.
    /// @return True when one complete byte at the address belongs to a mapped region.
    [[nodiscard]] bool is_mapped(Va address) const noexcept {
        const auto region_index = memory_region_index_at(address);
        if (!region_index) {
            return false;
        }
        const auto& region = storage_->memory_regions[*region_index];
        return address - region.start < region.size;
    }

    /// Reports whether a complete range belongs to an executable mapped region without copying its metadata.
    /// @param address First preferred virtual address to test.
    /// @param size Number of bytes that must fit in one executable region; defaults to a point lookup.
    /// @return True only when the entire range belongs to one executable region.
    [[nodiscard]] bool is_executable(Va address, std::uint64_t size = 1) const noexcept {
        if (size == 0U) {
            const auto region = find_memory_region(address, 0U);
            return region && region->executable;
        }
        const auto region_index = memory_region_index_at(address);
        if (!region_index) {
            return false;
        }
        const auto& region = storage_->memory_regions[*region_index];
        const auto offset = address - region.start;
        return region.executable && offset <= region.size && size <= region.size - offset;
    }

    /// Converts an RVA backed by file bytes to its raw file offset.
    /// @param rva In-image relative address; a virtual-only zero-fill tail has no file offset.
    /// @return File offset for a file-backed header/section byte, or a categorized translation error.
    /// Failure: Returns `outside_image`, `not_file_backed`, or `unmapped` without modifying the image.
    [[nodiscard]] std::expected<FileOffset, AddressError> rva_to_file_offset(Rva rva) const {
        if (rva >= storage_->optional.size_of_image) {
            return std::unexpected(AddressError{AddressErrorCode::outside_image, rva, 1, "RVA is outside SizeOfImage"});
        }
        if (rva < storage_->optional.size_of_headers && rva < file_bytes().size()) {
            return static_cast<FileOffset>(rva);
        }
        for (const auto& section : storage_->sections) {
            if (section.file_backed_size != 0 && rva >= section.aligned_virtual_address &&
                rva - section.aligned_virtual_address < section.loaded_size) {
                const auto relative = rva - section.aligned_virtual_address;
                if (relative >= section.file_backed_size) {
                    return std::unexpected(AddressError{AddressErrorCode::not_file_backed, rva, 1,
                                                        "RVA is in a virtual-only section tail"});
                }
                return section.raw_offset + relative;
            }
        }
        return std::unexpected(
            AddressError{AddressErrorCode::unmapped, rva, 1, "RVA is not covered by PE headers or a section"});
    }

    /// Converts a raw file offset in a header or section to an RVA.
    /// @param offset File-relative position that must belong to headers or section raw data.
    /// @return Corresponding RVA, or an error when the offset is unmapped or the result would overflow.
    /// Failure: Returns `unmapped` or `overflow`; the input image remains unchanged.
    [[nodiscard]] std::expected<Rva, AddressError> file_offset_to_rva(FileOffset offset) const {
        if (offset < storage_->optional.size_of_headers && offset < file_bytes().size()) {
            return static_cast<Rva>(offset);
        }
        for (const auto& section : storage_->sections) {
            if (section.file_backed_size != 0 && offset >= section.raw_offset &&
                offset - section.raw_offset < section.file_backed_size) {
                const auto relative = offset - section.raw_offset;
                if (relative > std::numeric_limits<Rva>::max() - section.aligned_virtual_address) {
                    return std::unexpected(AddressError{AddressErrorCode::overflow, offset, 1,
                                                        "File offset translation overflows an RVA"});
                }
                return section.aligned_virtual_address + static_cast<Rva>(relative);
            }
        }
        return std::unexpected(AddressError{AddressErrorCode::unmapped, offset, 1,
                                            "File offset is not covered by PE headers or section raw data"});
    }

    /// Converts an in-image RVA to its preferred-image virtual address.
    /// @param rva Relative address strictly inside SizeOfImage.
    /// @return Preferred VA after checked ImageBase addition.
    /// Failure: Returns `outside_image` when the RVA is outside the image or addition would overflow.
    [[nodiscard]] std::expected<Va, AddressError> rva_to_va(Rva rva) const {
        if (rva >= storage_->optional.size_of_image ||
            storage_->optional.image_base > std::numeric_limits<Va>::max() - rva) {
            return std::unexpected(
                AddressError{AddressErrorCode::outside_image, rva, 1, "RVA is outside the loaded image"});
        }
        return storage_->optional.image_base + rva;
    }

    /// Converts a preferred-image virtual address to an in-image RVA.
    /// @param va Preferred VA that must be at or above ImageBase and within SizeOfImage.
    /// @return Relative address representable by the PE's 32-bit RVA type.
    /// Failure: Returns `outside_image` when the VA precedes the base, exceeds SizeOfImage, or cannot fit an RVA.
    [[nodiscard]] std::expected<Rva, AddressError> va_to_rva(Va va) const {
        if (va < storage_->optional.image_base) {
            return std::unexpected(
                AddressError{AddressErrorCode::outside_image, va, 1, "Virtual address precedes the image base"});
        }
        const auto delta = va - storage_->optional.image_base;
        if (delta >= storage_->optional.size_of_image || delta > std::numeric_limits<Rva>::max()) {
            return std::unexpected(
                AddressError{AddressErrorCode::outside_image, va, 1, "Virtual address is outside SizeOfImage"});
        }
        return static_cast<Rva>(delta);
    }

    /// Borrows a bounded window from one mapped region without copying image-backed storage.
    /// @param address First preferred VA to read; it must begin inside one mapped region.
    /// @param maximum_size Upper bound for the returned window; the region tail may make the result shorter.
    /// @param require_executable True when the owning region must carry execute permission.
    /// @return A read-only window of at most `maximum_size` bytes, including zero-filled tails, or a checked failure.
    /// @remarks PE-backed windows borrow image storage; externally provided windows own their bounded bytes. Short
    /// windows allow instruction decoders to read up to a region boundary without an unbounded project-wide copy.
    /// Failure: Returns `overflow`, `outside_image`, or `unmapped` for unrepresentable, out-of-image, gap, or denied
    /// ranges.
    [[nodiscard]] std::expected<MemoryWindow, MemoryError>
    read_memory_window(Va address, std::uint64_t maximum_size, bool require_executable = false) const {
        const auto reject = [&](MemoryErrorCode code, std::string message)
            -> std::expected<MemoryWindow, MemoryError> {
            MemoryError error{code, address, maximum_size, std::move(message)};
            log_memory_failure("read_memory_window", error);
            return std::unexpected(std::move(error));
        };
        if (maximum_size > std::numeric_limits<std::size_t>::max()) {
            return reject(MemoryErrorCode::overflow, "Requested memory range is too large");
        }
        if (storage_->memory_read_handler) {
            const auto region_index = memory_region_index_at(address);
            if (!region_index)
                return reject(MemoryErrorCode::unmapped, "Requested address is outside project memory regions");
            const MemoryRegion& region = storage_->memory_regions[*region_index];
            const std::uint64_t offset = address - region.start;
            if (offset >= region.size)
                return reject(MemoryErrorCode::unmapped, "Requested address is at the end of a project memory region");
            if (require_executable && !region.executable)
                return reject(MemoryErrorCode::unmapped, "Requested project memory region is not executable");
            const auto window_size = static_cast<std::size_t>(
                std::min<std::uint64_t>(maximum_size, region.size - offset));
            if (window_size == 0U)
                return reject(MemoryErrorCode::unmapped, "Requested project memory range has no readable bytes");
            auto bytes = storage_->memory_read_handler(address, window_size);
            if (!bytes) {
                log_memory_failure("read_memory_window", bytes.error());
                return std::unexpected(bytes.error());
            }
            if (bytes->size() != window_size)
                return reject(MemoryErrorCode::unmapped,
                              "Project memory provider returned an incomplete byte window");
            return MemoryWindow{std::move(*bytes)};
        }
        const auto rva = va_to_rva(address);
        if (!rva) {
            return reject(MemoryErrorCode::outside_image, "Requested address is outside SizeOfImage");
        }
        const auto region_index = memory_region_index_at(address);
        if (region_index) {
            const auto& region = storage_->memory_regions[*region_index];
            const auto offset = address - region.start;
            if (offset < region.size) {
                if (require_executable && !region.executable) {
                    return reject(MemoryErrorCode::unmapped, "Requested memory region is not executable");
                }
                const auto available_in_image = storage_->optional.size_of_image - *rva;
                const auto available_in_region = region.size - offset;
                const auto window_size = static_cast<std::size_t>(std::min<std::uint64_t>(
                    {maximum_size, available_in_image, available_in_region}));
                if (window_size == 0U) {
                    return reject(MemoryErrorCode::unmapped, "Requested memory region has no readable bytes");
                }
                if (storage_->memory_read_handler) {
                    auto bytes = storage_->memory_read_handler(address, window_size);
                    if (!bytes) {
                        log_memory_failure("read_memory_window", bytes.error());
                        return std::unexpected(bytes.error());
                    }
                    if (bytes->size() != window_size)
                        return reject(MemoryErrorCode::unmapped,
                                      "External memory provider returned an incomplete byte window");
                    return MemoryWindow{std::move(*bytes)};
                }
                if (static_cast<std::size_t>(*rva) > storage_->mapped_image.size() ||
                    window_size > storage_->mapped_image.size() - static_cast<std::size_t>(*rva))
                    return reject(MemoryErrorCode::unmapped, "Loaded image byte storage is unavailable");
                return MemoryWindow{std::span<const Byte>{storage_->mapped_image}.subspan(
                    static_cast<std::size_t>(*rva), window_size)};
            }
        }
        return reject(MemoryErrorCode::unmapped, "Requested range crosses an unmapped image gap");
    }

    /// Reads bytes from a mapped region and returns zero-filled virtual tails.
    /// @param address First preferred VA to read; it must begin in the loaded image.
    /// @param size Requested byte count; the entire range must fit one mapped region and one host allocation.
    /// @return A complete copy of the mapped bytes, including zero-fill, or a checked failure with no partial result.
    /// Failure: Returns `overflow`, `outside_image`, or `unmapped` for unrepresentable, out-of-image, or gap ranges.
    [[nodiscard]] std::expected<std::vector<Byte>, MemoryError> read_memory(Va address, std::uint64_t size) const {
        const auto reject = [&](MemoryErrorCode code, std::string message)
            -> std::expected<std::vector<Byte>, MemoryError> {
            MemoryError error{code, address, size, std::move(message)};
            // Failed reads are rare compared with successful byte access, so a structured DEBUG record makes
            // provider gaps diagnosable without adding spans or log work to the hot success path.
            log_memory_failure("read_memory", error);
            return std::unexpected(std::move(error));
        };
        if (size > std::numeric_limits<std::size_t>::max()) {
            return reject(MemoryErrorCode::overflow, "Requested memory range is too large");
        }
        if (storage_->memory_read_handler) {
            const auto region_index = memory_region_index_at(address);
            if (!region_index)
                return reject(MemoryErrorCode::unmapped, "Requested address is outside project memory regions");
            const MemoryRegion& region = storage_->memory_regions[*region_index];
            const std::uint64_t offset = address - region.start;
            if (offset > region.size || size > region.size - offset)
                return reject(MemoryErrorCode::unmapped,
                              "Requested project memory range crosses a mapped-region boundary");
            auto bytes = storage_->memory_read_handler(address, size);
            if (!bytes) {
                log_memory_failure("read_memory", bytes.error());
                return std::unexpected(bytes.error());
            }
            if (bytes->size() != size)
                return reject(MemoryErrorCode::unmapped, "Project memory provider returned an incomplete byte range");
            return std::move(*bytes);
        }
        auto rva = va_to_rva(address);
        if (!rva || size > storage_->optional.size_of_image - *rva) {
            return reject(MemoryErrorCode::outside_image, "Requested memory range is outside SizeOfImage");
        }
        const auto region_index = memory_region_index_at(address);
        if (region_index) {
            const auto& region = storage_->memory_regions[*region_index];
            const auto delta = address - region.start;
            if (delta <= region.size && size <= region.size - delta) {
                if (storage_->memory_read_handler) {
                    auto bytes = storage_->memory_read_handler(address, size);
                    if (!bytes) {
                        log_memory_failure("read_memory", bytes.error());
                        return std::unexpected(bytes.error());
                    }
                    if (bytes->size() != size)
                        return reject(MemoryErrorCode::unmapped,
                                      "External memory provider returned an incomplete byte range");
                    return std::move(*bytes);
                }
                const auto image_offset = static_cast<std::size_t>(*rva);
                if (image_offset > storage_->mapped_image.size() ||
                    size > storage_->mapped_image.size() - image_offset)
                    return reject(MemoryErrorCode::unmapped, "Loaded image byte storage is unavailable");
                return std::vector<Byte>(storage_->mapped_image.begin() + image_offset,
                                         storage_->mapped_image.begin() + image_offset +
                                             static_cast<std::size_t>(size));
            }
        }
        return reject(MemoryErrorCode::unmapped, "Requested range crosses an unmapped image gap");
    }

    /// Reads one byte from a mapped image region.
    /// @param address Preferred VA of the requested byte.
    /// @return The byte value or the same checked error produced by a one-byte `read_memory` request.
    [[nodiscard]] std::expected<Byte, MemoryError> read_byte(Va address) const {
        auto bytes = read_memory(address, 1);
        if (!bytes) {
            return std::unexpected(bytes.error());
        }
        return bytes->front();
    }

    /// Copies a resource leaf payload from the mapped image or reports a checked memory error.
    /// @param leaf Candidate leaf; every path/address/size attribute must match a leaf owned by this parsed image.
    /// @return A copy of the complete payload, including valid zero-length payloads, or a checked error.
    /// Failure: Returns `outside_image` for a foreign leaf or invalid RVA, and propagates mapped-read failures.
    [[nodiscard]] std::expected<std::vector<Byte>, MemoryError> read_resource_payload(const ResourceLeaf& leaf) const {
        const auto reject = [&](Va address, std::uint64_t size, std::string message)
            -> std::expected<std::vector<Byte>, MemoryError> {
            MemoryError error{MemoryErrorCode::outside_image, address, size, std::move(message)};
            log_memory_failure("read_resource_payload", error);
            return std::unexpected(std::move(error));
        };
        const auto same_identifier = [](const ResourceIdentifier& left, const ResourceIdentifier& right) {
            return left.named == right.named && left.id == right.id && left.name == right.name;
        };
        // Match the complete parsed path and extent, not merely the RVA, so a caller cannot use this convenience API
        // to read an arbitrary image range by fabricating a ResourceLeaf value.
        const bool is_parsed_leaf =
            storage_->resources &&
            std::any_of(storage_->resources->leaves.begin(), storage_->resources->leaves.end(),
                        [&](const ResourceLeaf& parsed) {
                            return same_identifier(parsed.type, leaf.type) && same_identifier(parsed.name, leaf.name) &&
                                   same_identifier(parsed.language, leaf.language) &&
                                   parsed.data_rva == leaf.data_rva && parsed.size == leaf.size &&
                                   parsed.code_page == leaf.code_page && parsed.reserved == leaf.reserved &&
                                   parsed.file_offset == leaf.file_offset;
                        });
        if (!is_parsed_leaf) {
            return reject(leaf.data_rva, leaf.size, "Resource leaf does not belong to the parsed resource tree");
        }
        if (leaf.size == 0) {
            return std::vector<Byte>{};
        }
        auto address = rva_to_va(leaf.data_rva);
        if (!address) {
            return reject(leaf.data_rva, leaf.size, "Resource payload RVA is outside the loaded image");
        }
        return read_memory(*address, leaf.size);
    }

    /// Copies the indexed resource leaf payload from the parsed resource tree.
    /// @param leaf_index Zero-based index into the parsed tree's flattened `leaves` sequence.
    /// @return A copy of that leaf's payload, or an index/mapping error when the resource is unavailable.
    /// Failure: Returns `outside_image` when no resource tree exists or the index is out of range.
    [[nodiscard]] std::expected<std::vector<Byte>, MemoryError> read_resource_payload(std::size_t leaf_index) const {
        if (!storage_->resources || leaf_index >= storage_->resources->leaves.size()) {
            MemoryError error{MemoryErrorCode::outside_image, 0, 0,
                              "Resource leaf index is outside the parsed resource tree"};
            log_memory_failure("read_resource_payload", error);
            return std::unexpected(std::move(error));
        }
        return read_resource_payload(storage_->resources->leaves[leaf_index]);
    }

private:
    /// Finds the sorted-index candidate that begins before an address without copying the region's name or flags.
    /// @param address Preferred VA used for the point lookup.
    /// @return The unique containing-or-end-boundary region index, or empty when the address is in a gap.
    [[nodiscard]] std::optional<std::size_t> memory_region_index_at(Va address) const noexcept {
        const auto& order = storage_->memory_region_indices_by_start;
        const auto after = std::upper_bound(
            order.begin(), order.end(), address, [&](Va query, std::size_t index) {
                return query < storage_->memory_regions[index].start;
            });
        if (after == order.begin()) {
            return std::nullopt;
        }
        const auto index = *std::prev(after);
        const auto& region = storage_->memory_regions[index];
        return address - region.start <= region.size ? std::optional<std::size_t>{index} : std::nullopt;
    }

    /// Unique owner for all image data; keeping it non-null makes every read-only accessor safe after construction.
    std::unique_ptr<Storage> storage_;

    friend class PeLoader;
};

/// Forward-declares the exported loader used by LoadedPeImage's friend declaration.
export class PeLoader;

} // namespace pe

namespace pe {

// Ported/adapted from Ghidra:
// ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/opinion/AbstractPeDebugLoader.java
// ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/mz/DOSHeader.java
// Directory parsers preserve PE bytes and metadata but do not create Ghidra Program/DB objects.

namespace {

/// Constructs a parser error without throwing from attacker-controlled input handling.
/// @tparam T Result type carried by `std::expected`; using one helper keeps parse failures consistently structured.
/// @param code Stable failure category used by the public API.
/// @param offset File-relative position associated with the failed validation.
/// @param message English diagnostic describing the rejected input; ownership is moved into the result.
/// @return An unexpected value containing the complete diagnostic; this helper performs no I/O or mutation.
template <typename T>
[[nodiscard]] std::expected<T, ParseError> parse_failure(ParseErrorCode code, FileOffset offset, std::string message) {
    return std::unexpected(ParseError{code, offset, std::move(message)});
}

/// Returns the stable lowercase category for parser telemetry and structured diagnostics.
/// @param code Typed parser error category assigned by the validation or decoding stage.
/// @return Bounded category spelling that does not include the diagnostic message or input bytes.
[[nodiscard]] std::string_view parse_error_code_name(ParseErrorCode code) noexcept {
    switch (code) {
        case ParseErrorCode::empty_input: return "empty_input";
        case ParseErrorCode::io_failure: return "io_failure";
        case ParseErrorCode::truncated: return "truncated";
        case ParseErrorCode::invalid_dos_signature: return "invalid_dos_signature";
        case ParseErrorCode::invalid_pe_signature: return "invalid_pe_signature";
        case ParseErrorCode::invalid_dos_offset: return "invalid_dos_offset";
        case ParseErrorCode::invalid_optional_header: return "invalid_optional_header";
        case ParseErrorCode::invalid_alignment: return "invalid_alignment";
        case ParseErrorCode::invalid_image_size: return "invalid_image_size";
        case ParseErrorCode::invalid_section_table: return "invalid_section_table";
        case ParseErrorCode::invalid_section_range: return "invalid_section_range";
        case ParseErrorCode::invalid_directory: return "invalid_directory";
        case ParseErrorCode::invalid_import: return "invalid_import";
        case ParseErrorCode::invalid_export: return "invalid_export";
        case ParseErrorCode::invalid_relocation: return "invalid_relocation";
        case ParseErrorCode::invalid_debug_data: return "invalid_debug_data";
        case ParseErrorCode::invalid_resource: return "invalid_resource";
        case ParseErrorCode::invalid_certificate: return "invalid_certificate";
        case ParseErrorCode::unsupported: return "unsupported";
        case ParseErrorCode::limit_exceeded: return "limit_exceeded";
    }
    return "unknown";
}

/// Renders a parser offset for humans while preserving a numeric field for filtering and arithmetic.
/// @param offset File offset or RVA supplied by the stage that detected the error.
/// @return Lowercase hexadecimal representation prefixed with `0x`.
[[nodiscard]] std::string parse_offset_hex(FileOffset offset) {
    std::ostringstream rendered;
    rendered << "0x" << std::hex << std::nouppercase << offset;
    return rendered.str();
}

} // namespace

/// Emits metadata-only diagnostics when a consumer requests bytes the mapped PE image cannot provide.
/// @param source Stable low-cardinality operation name identifying the checked memory API.
/// @param error Typed failure; the diagnostic text is deliberately omitted because it can contain caller data.
/// The exported definition stays outside the anonymous parser-helper namespace so it satisfies the public declaration.
export void log_memory_failure(std::string_view source, const MemoryError& error) {
    const std::string_view category = error.code == MemoryErrorCode::overflow ? "overflow"
                                     : error.code == MemoryErrorCode::outside_image ? "outside_image"
                                                                                   : "unmapped";
    const std::string_view size_bucket = error.size == 0U ? "zero"
                                         : error.size == 1U ? "one_byte"
                                         : error.size <= 16U ? "small"
                                         : error.size <= 4096U ? "medium"
                                                               : "large";
    telemetry::log(telemetry::Severity::debug, "pe_loader", "PE memory request could not be satisfied",
                   std::array{telemetry::Field{"recode.pe.memory.source", std::string{source}},
                              telemetry::Field{"recode.pe.memory.error_category", std::string{category}},
                              telemetry::Field{"recode.pe.memory.address_hex", parse_offset_hex(error.address)},
                              telemetry::Field{"recode.pe.memory.size_bucket", std::string{size_bucket}}});
}

namespace {

/// Attaches only bounded typed parser error data to a span; messages may contain paths and are intentionally omitted.
/// @param span Active parser stage or outer parse span receiving the failure fields.
/// @param error Typed failure returned by the parser stage.
/// @param stage Stable parser stage name where the error was observed.
/// @param offset_kind Addressing domain used by the error offset, either file_offset or rva.
void record_parse_error(telemetry::Span& span, const ParseError& error, std::string_view stage,
                        std::string_view offset_kind = "file_offset") {
    span.attribute("recode.pe.parse.error_code", parse_error_code_name(error.code));
    span.attribute("recode.pe.parse.error_stage", stage);
    span.attribute("recode.pe.parse.offset_kind", offset_kind);
    span.attribute("recode.pe.parse.error_offset", static_cast<std::int64_t>(error.offset));
    span.attribute("recode.pe.parse.error_offset_hex", parse_offset_hex(error.offset));
}

/// Returns true when adding two unsigned values would overflow.
/// @param left First operand in the address/range calculation.
/// @param right Addend whose inclusion must remain representable.
/// @return True if the mathematical sum exceeds the 64-bit unsigned range.
[[nodiscard]] bool add_overflow(std::uint64_t left, std::uint64_t right) noexcept {
    return right > std::numeric_limits<std::uint64_t>::max() - left;
}

/// Returns true when multiplying two unsigned values would overflow.
/// @param left First factor, commonly an entry count.
/// @param right Second factor, commonly an encoded record size.
/// @return True if the product cannot be represented as a 64-bit unsigned value.
[[nodiscard]] bool multiply_overflow(std::uint64_t left, std::uint64_t right) noexcept {
    return left != 0 && right > std::numeric_limits<std::uint64_t>::max() / left;
}

/// Rounds a PE size or RVA upward without allowing the alignment calculation to wrap.
// Related source: ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/SectionHeader.java
/// @param value Unrounded value to place on an alignment boundary.
/// @param alignment Positive alignment unit; zero is invalid because rounding would be undefined.
/// @return Least aligned value greater than or equal to `value`, or empty if alignment/addition is unrepresentable.
[[nodiscard]] std::optional<std::uint64_t> align_up_checked(std::uint64_t value, std::uint32_t alignment) noexcept {
    // Check the precondition and carry before adding alignment-1; unsigned wrap would turn a large PE extent small.
    if (alignment == 0 || value > std::numeric_limits<std::uint64_t>::max() - (alignment - 1U)) {
        return std::nullopt;
    }
    const auto rounded = value + alignment - 1U;
    return rounded - (rounded % alignment);
}

/// Converts a bounded file offset to size_t after a range check.
/// @param offset First file byte requested.
/// @param size Number of bytes requested from that offset.
/// @param extent Size of the complete input span to which the range must be confined.
/// @return True only when `[offset, offset + size)` fits within `extent`, using subtraction to avoid overflow.
[[nodiscard]] bool valid_range(FileOffset offset, std::uint64_t size, std::size_t extent) noexcept {
    return offset <= extent && size <= extent - static_cast<std::size_t>(offset);
}

/// Reads little-endian integers from a byte span with checked bounds.
/// The reader borrows immutable storage: callers must keep the original span alive for each operation. Every
/// multi-byte read first validates the entire encoded field, so truncated input never yields a partial integer.
class Reader {
public:
    /// Creates a non-owning reader over immutable PE file bytes.
    /// @param bytes Complete source span; its lifetime must outlast all uses of this reader.
    /// @post No bytes are copied and reads are restricted to this span.
    explicit Reader(std::span<const Byte> bytes) noexcept : bytes_(bytes) {}

    /// Checks that a complete range exists in the input span.
    /// @param offset File-relative start of the requested range.
    /// @param size Number of bytes that must be available.
    /// @param what Field/record label included in a truncation diagnostic.
    /// @return Success for a fully contained range, otherwise a `truncated` parse error at `offset`.
    [[nodiscard]] std::expected<void, ParseError> require(FileOffset offset, std::uint64_t size,
                                                          std::string_view what) const {
        if (!valid_range(offset, size, bytes_.size())) {
            return std::unexpected(
                ParseError{ParseErrorCode::truncated, offset, std::string("Truncated ") + std::string(what)});
        }
        return {};
    }

    /// Reads one byte at a checked file offset.
    /// @param offset File-relative location of the byte.
    /// @param what Field label used if the byte is missing.
    /// @return The byte value or the checked truncation error from `require`.
    [[nodiscard]] std::expected<Byte, ParseError> u8(FileOffset offset, std::string_view what) const {
        auto checked = require(offset, 1, what);
        if (!checked) {
            return std::unexpected(checked.error());
        }
        return bytes_[static_cast<std::size_t>(offset)];
    }

    /// Reads a little-endian 16-bit integer.
    /// @param offset File-relative beginning of the two-byte field.
    /// @param what Field label used if either encoded byte is unavailable.
    /// @return The zero-extended little-endian value or a truncation error.
    [[nodiscard]] std::expected<std::uint16_t, ParseError> u16(FileOffset offset, std::string_view what) const {
        auto checked = require(offset, 2, what);
        if (!checked) {
            return std::unexpected(checked.error());
        }
        const auto index = static_cast<std::size_t>(offset);
        return static_cast<std::uint16_t>(bytes_[index]) | (static_cast<std::uint16_t>(bytes_[index + 1]) << 8U);
    }

    /// Reads a little-endian 32-bit integer.
    /// @param offset File-relative beginning of the four-byte field.
    /// @param what Field label used if any encoded byte is unavailable.
    /// @return The zero-extended little-endian value or a truncation error.
    [[nodiscard]] std::expected<std::uint32_t, ParseError> u32(FileOffset offset, std::string_view what) const {
        auto checked = require(offset, 4, what);
        if (!checked) {
            return std::unexpected(checked.error());
        }
        const auto index = static_cast<std::size_t>(offset);
        return static_cast<std::uint32_t>(bytes_[index]) | (static_cast<std::uint32_t>(bytes_[index + 1]) << 8U) |
               (static_cast<std::uint32_t>(bytes_[index + 2]) << 16U) |
               (static_cast<std::uint32_t>(bytes_[index + 3]) << 24U);
    }

    /// Reads a little-endian 64-bit integer.
    /// @param offset File-relative beginning of the eight-byte field.
    /// @param what Field label used if any encoded byte is unavailable.
    /// @return The little-endian value or a truncation error before any byte is consumed.
    [[nodiscard]] std::expected<std::uint64_t, ParseError> u64(FileOffset offset, std::string_view what) const {
        auto checked = require(offset, 8, what);
        if (!checked) {
            return std::unexpected(checked.error());
        }
        const auto index = static_cast<std::size_t>(offset);
        std::uint64_t value = 0;
        for (std::size_t byte_index = 0; byte_index < 8; ++byte_index) {
            value |= static_cast<std::uint64_t>(bytes_[index + byte_index]) << (byte_index * 8U);
        }
        return value;
    }

    /// Returns a checked immutable file subspan.
    /// @param offset File-relative start of the requested byte range.
    /// @param size Number of bytes to expose.
    /// @param what Field label used if the requested range is truncated.
    /// @return A borrowed view into the input bytes; it remains valid only as long as the original span does.
    [[nodiscard]] std::expected<std::span<const Byte>, ParseError> span(FileOffset offset, std::uint64_t size,
                                                                        std::string_view what) const {
        auto checked = require(offset, size, what);
        if (!checked) {
            return std::unexpected(checked.error());
        }
        return bytes_.subspan(static_cast<std::size_t>(offset), static_cast<std::size_t>(size));
    }

    /// Returns the complete source byte span.
    /// @return The immutable borrowed input view, with the same lifetime as the span passed to the constructor.
    [[nodiscard]] std::span<const Byte> bytes() const noexcept {
        return bytes_;
    }

private:
    /// Borrowed source bytes; the constructor does not copy, own, or extend this span's lifetime.
    std::span<const Byte> bytes_;
};

/// Converts a raw machine value to the public architecture enum.
/// @param raw Exact IMAGE_FILE_HEADER.Machine value read from the file.
/// @return Matching known architecture or `Machine::unknown`; the caller retains `raw` for lossless reporting.
[[nodiscard]] Machine decode_machine(std::uint16_t raw) noexcept {
    switch (raw) {
        case static_cast<std::uint16_t>(Machine::i386):
            return Machine::i386;
        case static_cast<std::uint16_t>(Machine::amd64):
            return Machine::amd64;
        case static_cast<std::uint16_t>(Machine::arm):
            return Machine::arm;
        case static_cast<std::uint16_t>(Machine::armnt):
            return Machine::armnt;
        case static_cast<std::uint16_t>(Machine::thumb):
            return Machine::thumb;
        case static_cast<std::uint16_t>(Machine::arm64):
            return Machine::arm64;
        case static_cast<std::uint16_t>(Machine::arm64ec):
            return Machine::arm64ec;
        case static_cast<std::uint16_t>(Machine::arm64x):
            return Machine::arm64x;
        case static_cast<std::uint16_t>(Machine::ia64):
            return Machine::ia64;
        case static_cast<std::uint16_t>(Machine::mips16):
            return Machine::mips16;
        case static_cast<std::uint16_t>(Machine::mipsfpu):
            return Machine::mipsfpu;
        case static_cast<std::uint16_t>(Machine::mipsfpu16):
            return Machine::mipsfpu16;
        case static_cast<std::uint16_t>(Machine::powerpc):
            return Machine::powerpc;
        case static_cast<std::uint16_t>(Machine::powerpcfp):
            return Machine::powerpcfp;
        case static_cast<std::uint16_t>(Machine::sh3):
            return Machine::sh3;
        case static_cast<std::uint16_t>(Machine::sh4):
            return Machine::sh4;
        case static_cast<std::uint16_t>(Machine::ebc):
            return Machine::ebc;
        case static_cast<std::uint16_t>(Machine::riscv32):
            return Machine::riscv32;
        case static_cast<std::uint16_t>(Machine::riscv64):
            return Machine::riscv64;
        case static_cast<std::uint16_t>(Machine::riscv128):
            return Machine::riscv128;
        case static_cast<std::uint16_t>(Machine::loongarch32):
            return Machine::loongarch32;
        case static_cast<std::uint16_t>(Machine::loongarch64):
            return Machine::loongarch64;
        default:
            return Machine::unknown;
    }
}

/// Converts a bounded byte sequence to a PE section name.
/// @param bytes At-most-eight-byte name field from IMAGE_SECTION_HEADER; the caller validates its source range.
/// @return Bytes up to the first NUL as a string; no scan can escape the supplied span.
[[nodiscard]] std::string section_name(std::span<const Byte> bytes) {
    const auto end = std::find(bytes.begin(), bytes.end(), Byte{0});
    return std::string(reinterpret_cast<const char*>(bytes.data()),
                       static_cast<std::size_t>(std::distance(bytes.begin(), end)));
}

/// Reads a bounded null-terminated byte string from a file offset without validating its text encoding.
/// @param reader Checked view over the complete input file.
/// @param offset File-relative start of the string.
/// @param maximum Maximum bytes that may be scanned; it is clipped to the remaining file extent.
/// @param what Field label used for truncation diagnostics.
/// @return The bytes preceding the first NUL, or an error if the bounded range contains no terminator.
[[nodiscard]] std::expected<std::string, ParseError> read_file_string(const Reader& reader, FileOffset offset,
                                                                      std::uint64_t maximum, std::string_view what) {
    auto checked = reader.require(offset, 0, what);
    if (!checked) {
        return std::unexpected(checked.error());
    }
    const auto bytes = reader.bytes();
    // Clamp the caller's format-derived limit to the physical file so finding a terminator never probes past input.
    if (offset > bytes.size() || maximum > bytes.size() - static_cast<std::size_t>(offset)) {
        maximum = bytes.size() - static_cast<std::size_t>(offset);
    }
    const auto begin = bytes.begin() + static_cast<std::ptrdiff_t>(offset);
    const auto end = begin + static_cast<std::ptrdiff_t>(maximum);
    const auto nul = std::find(begin, end, Byte{0});
    if (nul == end) {
        return parse_failure<std::string>(ParseErrorCode::truncated, offset,
                                          std::string("Unterminated ") + std::string(what));
    }
    return std::string(reinterpret_cast<const char*>(&*begin), static_cast<std::size_t>(std::distance(begin, nul)));
}

/// Encodes one Unicode scalar as UTF-8 for resource names.
/// @param output Destination string that receives the encoded bytes.
/// @param code_point Scalar value to encode; callers supply a decoded UTF-16 code point or replacement character.
/// @post Appends one to four UTF-8 bytes without clearing or otherwise changing existing output.
void append_utf8(std::string& output, std::uint32_t code_point) {
    if (code_point <= 0x7f) {
        output.push_back(static_cast<char>(code_point));
    } else if (code_point <= 0x7ff) {
        output.push_back(static_cast<char>(0xc0U | (code_point >> 6U)));
        output.push_back(static_cast<char>(0x80U | (code_point & 0x3fU)));
    } else if (code_point <= 0xffff) {
        output.push_back(static_cast<char>(0xe0U | (code_point >> 12U)));
        output.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3fU)));
        output.push_back(static_cast<char>(0x80U | (code_point & 0x3fU)));
    } else {
        output.push_back(static_cast<char>(0xf0U | (code_point >> 18U)));
        output.push_back(static_cast<char>(0x80U | ((code_point >> 12U) & 0x3fU)));
        output.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3fU)));
        output.push_back(static_cast<char>(0x80U | (code_point & 0x3fU)));
    }
}

/// Converts UTF-16 code units from a resource directory to UTF-8.
/// @param code_units Resource-name code units in on-disk order, without a trailing length prefix.
/// @return UTF-8 string; valid surrogate pairs become one scalar, while isolated surrogates become U+FFFD.
[[nodiscard]] std::string utf16_to_utf8(std::span<const std::uint16_t> code_units) {
    std::string output;
    for (std::size_t index = 0; index < code_units.size(); ++index) {
        std::uint32_t code_point = code_units[index];
        if (code_point >= 0xd800U && code_point <= 0xdbffU && index + 1 < code_units.size() &&
            code_units[index + 1] >= 0xdc00U && code_units[index + 1] <= 0xdfffU) {
            // Consume a low surrogate only when it forms a valid pair; malformed input must not merge unrelated units.
            code_point = 0x10000U + ((code_point - 0xd800U) << 10U) + (code_units[++index] - 0xdc00U);
        } else if (code_point >= 0xd800U && code_point <= 0xdfffU) {
            // Replace isolated surrogate halves so returned resource names are always valid UTF-8.
            code_point = 0xfffdU;
        }
        append_utf8(output, code_point);
    }
    return output;
}

/// Parses PE headers, maps sections, and decodes supported data directories.
/// Parsing is staged so structural headers establish safe image bounds before section bytes are copied or directory
/// pointers are followed. Strict mode turns recoverable table failures into errors; relaxed mode records diagnostics
/// while preserving a usable partial image. This type is private because callers consume only the owning image model.
class Parser {
public:
    /// Creates a parser over caller bytes while retaining no caller-owned lifetime.
    /// @param bytes Immutable PE input; it must remain alive until `run` completes because Reader borrows it.
    /// @param options Parsing switches and attacker-input limits copied into the parser for this operation.
    /// @param route Entry route used to distinguish caller-owned bytes from a file-read invocation.
    /// @post The parser owns no reference beyond the synchronous parse call and starts with empty decoded storage.
    Parser(std::span<const Byte> bytes, const LoadOptions& options, std::string_view route = "bytes",
           std::shared_ptr<const detail::MappedFile> mapped_source = {}, std::filesystem::path source_path = {})
        : reader_(bytes), options_(options), route_(route), mapped_source_(std::move(mapped_source)),
          source_path_(source_path.empty() ? std::filesystem::path{}
                                           : std::filesystem::absolute(source_path).lexically_normal()) {
        storage_.source_path = source_path_;
    }

    /// Runs all validation and returns an owning loaded image on success.
    /// @return Image that owns a copy of the source bytes and all decoded/mapped data.
    /// Failure: Returns the first fatal structural error; relaxed mode tolerates only the explicitly recoverable
    /// tables.
    /// @post On success, no returned view depends on the caller's input span; allocation failures are categorized.
    [[nodiscard]] std::expected<LoadedPeImage, ParseError> run() {
        telemetry::Span parser_span{"pe_loader.parser", telemetry::current_operation_id(),
                                    telemetry::SpanKind::internal, "pe_loader"};
        parser_span.attribute("recode.pe.parse.route", route_);
        parser_span.attribute("recode.pe.parse.input_file_size", static_cast<std::int64_t>(reader_.bytes().size()));
        parser_span.attribute("recode.pe.parse.strict", options_.strict);
        parser_span.attribute("recode.pe.parse.parse_directories", options_.parse_directories);
        parser_span.attribute("recode.pe.parse.parse_rich_header", options_.parse_rich_header);
        parser_span.attribute("recode.pe.parse.maximum_image_size", static_cast<std::int64_t>(options_.maximum_image_size));
        parser_span.attribute("recode.pe.parse.maximum_directory_entries",
                              static_cast<std::int64_t>(options_.maximum_directory_entries));
        parser_span.attribute("recode.pe.parse.maximum_resource_depth",
                              static_cast<std::int64_t>(options_.maximum_resource_depth));
        const auto finish_error = [&](const ParseError& error, std::string_view stage,
                                      std::string_view offset_kind = "file_offset") {
            record_parse_error(parser_span, error, stage, offset_kind);
            parser_span.fail("PE parser rejected the input");
            parser_span.result(error.code == ParseErrorCode::limit_exceeded ? "limit_exceeded" : "error");
            telemetry::log(telemetry::Severity::error, "pe_loader", "PE parsing failed",
                           std::array{telemetry::Field{"recode.pe.parse.error_code",
                                                       std::string{parse_error_code_name(error.code)}},
                                      telemetry::Field{"recode.pe.parse.error_stage", std::string{stage}},
                                      telemetry::Field{"recode.pe.parse.offset_kind", std::string{offset_kind}},
                                      telemetry::Field{"recode.pe.parse.error_offset_hex",
                                                       parse_offset_hex(error.offset)}});
        };

        auto input_copy = observe_stage("input_copy", [this]() -> std::expected<void, ParseError> {
            if (mapped_source_) {
                // Transfer ownership of the mapped view so every source-byte span remains valid without a heap copy.
                storage_.mapped_source = mapped_source_;
                return {};
            }
            try {
                storage_.file.assign(reader_.bytes().begin(), reader_.bytes().end());
                return {};
            } catch (const std::bad_alloc&) {
                // The public image owns its source bytes, so allocation failure is reported before parsing proceeds.
                return parse_failure<void>(ParseErrorCode::limit_exceeded, 0,
                                           "Unable to retain the PE input bytes");
            }
        });
        if (!input_copy) {
            finish_error(input_copy.error(), "input_copy");
            return std::unexpected(input_copy.error());
        }
        auto headers = observe_stage("headers", [this] { return parse_headers(); });
        if (!headers) {
            finish_error(headers.error(), "headers");
            return std::unexpected(headers.error());
        }
        parser_span.attribute("recode.pe.machine", machine_name(storage_.coff.machine));
        parser_span.attribute("recode.pe.machine_raw", static_cast<std::int64_t>(storage_.coff.machine_raw));
        parser_span.attribute("recode.pe.format", storage_.optional.pe32_plus ? "pe32_plus" : "pe32");
        parser_span.attribute("recode.pe.section_count", static_cast<std::int64_t>(storage_.sections.size()));
        parser_span.attribute("recode.pe.directory_count", static_cast<std::int64_t>(storage_.directories.size()));
        parser_span.attribute("recode.pe.pointer_width_bytes", storage_.optional.pe32_plus ? std::int64_t{8} : std::int64_t{4});
        parser_span.attribute("recode.pe.image_base_hex", parse_offset_hex(storage_.optional.image_base));
        parser_span.attribute("recode.pe.entry_rva_hex", parse_offset_hex(storage_.optional.address_of_entry_point));
        parser_span.attribute("recode.pe.section_alignment", static_cast<std::int64_t>(storage_.optional.section_alignment));
        parser_span.attribute("recode.pe.file_alignment", static_cast<std::int64_t>(storage_.optional.file_alignment));
        parser_span.attribute("recode.pe.declared_image_size", static_cast<std::int64_t>(storage_.optional.size_of_image));

        auto symbols = observe_stage("coff_symbols", [this] { return parse_coff_symbols(); });
        if (!symbols) {
            if (options_.strict) {
                finish_error(symbols.error(), "coff_symbols");
                return std::unexpected(symbols.error());
            }
            // COFF symbols are auxiliary metadata, so relaxed mode can still return a mapped image while exposing
            // the failed symbol-table stage through partial status and diagnostics.
            record_partial(symbols.error());
        }
        std::size_t auxiliary_symbols = 0;
        for (const auto& symbol : storage_.coff_symbols) {
            auxiliary_symbols += symbol.auxiliary_count;
        }
        parser_span.attribute("recode.pe.coff_primary_symbol_count", static_cast<std::int64_t>(storage_.coff_symbols.size()));
        parser_span.attribute("recode.pe.coff_auxiliary_symbol_count", static_cast<std::int64_t>(auxiliary_symbols));
        parser_span.attribute("recode.pe.coff_symbol_table_declared",
                              storage_.coff.pointer_to_symbol_table != 0U && storage_.coff.number_of_symbols != 0U);
        parser_span.attribute("recode.pe.coff.string_table_present", coff_string_table_present_);

        auto mapping = observe_stage("map_image", [this] { return map_image(); });
        if (!mapping) {
            finish_error(mapping.error(), "map_image");
            return std::unexpected(mapping.error());
        }
        std::uint64_t file_backed_bytes = 0;
        std::uint64_t zero_fill_bytes = 0;
        std::size_t executable_regions = 0;
        std::size_t writable_regions = 0;
        std::size_t ignored_zero_size_sections = 0;
        std::map<std::string, std::int64_t, std::less<>> region_permissions;
        for (const auto& section : storage_.sections) {
            file_backed_bytes += section.file_backed_size;
            ignored_zero_size_sections += section.loaded_size == 0U ? 1U : 0U;
            if (section.loaded_size > section.file_backed_size) {
                zero_fill_bytes += section.loaded_size - section.file_backed_size;
            }
        }
        for (const auto& region : storage_.memory_regions) {
            executable_regions += region.executable ? 1U : 0U;
            writable_regions += region.writable ? 1U : 0U;
            std::string permissions;
            permissions.push_back(region.readable ? 'r' : '-');
            permissions.push_back(region.writable ? 'w' : '-');
            permissions.push_back(region.executable ? 'x' : '-');
            ++region_permissions[std::move(permissions)];
        }
        parser_span.attribute("recode.pe.mapped_region_count", static_cast<std::int64_t>(storage_.memory_regions.size()));
        parser_span.attribute("recode.pe.executable_region_count", static_cast<std::int64_t>(executable_regions));
        parser_span.attribute("recode.pe.writable_region_count", static_cast<std::int64_t>(writable_regions));
        parser_span.attribute("recode.pe.file_backed_bytes", static_cast<std::int64_t>(file_backed_bytes));
        parser_span.attribute("recode.pe.zero_fill_bytes", static_cast<std::int64_t>(zero_fill_bytes));
        parser_span.attribute("recode.pe.mapped_image_size", static_cast<std::int64_t>(storage_.mapped_image.size()));
        parser_span.attribute("recode.pe.maximum_image_size", static_cast<std::int64_t>(options_.maximum_image_size));
        parser_span.attribute("recode.pe.ignored_zero_size_section_count",
                              static_cast<std::int64_t>(ignored_zero_size_sections));
        for (const auto& [permissions, count] : region_permissions) {
            parser_span.attribute("recode.pe.region.permissions." + permissions + ".count", count);
        }
        if (options_.parse_directories) {
            // Directory traversal is optional for callers that need only validated layout and mapped image bytes.
            auto directories = observe_stage("directory_dispatch", [this] { return parse_directories(); });
            if (!directories) {
                const std::string_view offset_kind = directories.error().code == ParseErrorCode::invalid_certificate
                                                         ? "file_offset"
                                                         : "rva";
                finish_error(directories.error(), "directory_dispatch", offset_kind);
                return std::unexpected(directories.error());
            }
        }
        parser_span.attribute("recode.pe.export_entry_count", static_cast<std::int64_t>(storage_.exported_symbols.size()));
        parser_span.attribute("recode.pe.named_export_count", static_cast<std::int64_t>(std::ranges::count_if(
                                                                        storage_.exported_symbols,
                                                                        [](const auto& item) { return item.name.has_value(); })));
        parser_span.attribute("recode.pe.forwarded_export_count", static_cast<std::int64_t>(std::ranges::count_if(
                                                                           storage_.exported_symbols,
                                                                           [](const auto& item) { return item.forwarded; })));
        parser_span.attribute("recode.pe.import_descriptor_count", static_cast<std::int64_t>(storage_.imports.size()));
        std::size_t imported_symbols = 0;
        for (const auto& descriptor : storage_.imports) {
            imported_symbols += descriptor.symbols.size();
        }
        parser_span.attribute("recode.pe.import_symbol_count", static_cast<std::int64_t>(imported_symbols));
        parser_span.attribute("recode.pe.iat_entry_count", static_cast<std::int64_t>(storage_.iat_entries.size()));
        parser_span.attribute("recode.pe.relocation_block_count", static_cast<std::int64_t>(storage_.relocations.size()));
        std::size_t relocation_count = 0;
        for (const auto& block : storage_.relocations) {
            relocation_count += block.entries.size();
        }
        parser_span.attribute("recode.pe.relocation_entry_count", static_cast<std::int64_t>(relocation_count));
        parser_span.attribute("recode.pe.debug_entry_count", static_cast<std::int64_t>(storage_.debug_entries.size()));
        parser_span.attribute("recode.pe.exception_function_count",
                              static_cast<std::int64_t>(storage_.exception_functions.size()));
        parser_span.attribute("recode.pe.tls_callback_count",
                              static_cast<std::int64_t>(storage_.tls ? storage_.tls->callback_addresses.size() : 0U));
        parser_span.attribute("recode.pe.resource_leaf_count",
                              static_cast<std::int64_t>(storage_.resources ? storage_.resources->leaves.size() : 0U));
        parser_span.attribute("recode.pe.certificate_count", static_cast<std::int64_t>(storage_.certificates.size()));
        parser_span.attribute("recode.pe.bound_import_count", static_cast<std::int64_t>(storage_.bound_imports.size()));
        parser_span.attribute("recode.pe.delay_import_count", static_cast<std::int64_t>(storage_.delay_imports.size()));
        parser_span.attribute("recode.pe.clr_header_present", storage_.clr_header.has_value());
        std::map<ParseErrorCode, std::int64_t> partial_error_counts;
        for (const auto& diagnostic : storage_.parse_diagnostics) {
            ++partial_error_counts[diagnostic.code];
        }
        for (const auto& [code, count] : partial_error_counts) {
            const std::string key = "recode.pe.parse.partial_error." + std::string{parse_error_code_name(code)} + ".count";
            parser_span.attribute(key, count);
        }
        parser_span.attribute("recode.pe.parse.retained_diagnostic_count",
                              static_cast<std::int64_t>(storage_.parse_diagnostics.size()));
        if (storage_.parse_status == ParseStatus::partial) {
            parser_span.result("partial");
            telemetry::log(telemetry::Severity::warning, "pe_loader", "PE image parsed with partial metadata",
                           std::array{telemetry::Field{"recode.pe.machine", std::string{machine_name(storage_.coff.machine)}},
                                      telemetry::Field{"recode.pe.parse.strict", options_.strict},
                                      telemetry::Field{"recode.pe.parse.retained_diagnostic_count",
                                                       static_cast<std::int64_t>(storage_.parse_diagnostics.size())}});
        } else {
            parser_span.result("complete");
        }
        return LoadedPeImage(std::make_unique<LoadedPeImage::Storage>(std::move(storage_)));
    }

private:
    /// Runs one parser boundary under a child span and emits only typed error metadata.
    /// @tparam Action Callable that executes one bounded parsing stage and returns an expected result.
    /// @param stage Stable low-cardinality parser stage name used in the child span.
    /// @param action Synchronous stage operation; it must not retain parser references after returning.
    /// @param offset_kind Addressing domain for stage errors, either file_offset or rva.
    /// @return The stage's original expected result, with its error unchanged for the caller.
    template <typename Action>
    [[nodiscard]] auto observe_stage(std::string_view stage, Action&& action,
                                    std::string_view offset_kind = "file_offset") {
        telemetry::Span span{"pe_loader.parse." + std::string{stage}, telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        span.attribute("recode.pe.parse.stage", stage);
        auto result = std::invoke(std::forward<Action>(action));
        if (!result) {
            record_parse_error(span, result.error(), stage, offset_kind);
            span.fail("PE parser stage failed");
            span.result(result.error().code == ParseErrorCode::limit_exceeded ? "limit_exceeded" : "error");
        } else {
            span.result("ok");
        }
        return result;
    }

    /// Parses DOS, NT, COFF, optional-header, directory, and section metadata.
    /// @return Success after required headers and section table have been decoded and validated.
    /// Failure: Returns a categorized error for missing signatures, truncated records, invalid alignment, or bad
    /// ranges.
    /// @post Populates header, directory, and section state but does not allocate the mapped image.
    [[nodiscard]] std::expected<void, ParseError> parse_headers() {
        // These spans stop at format-stage boundaries so malformed input can be located without tracing individual
        // field reads or adding per-section telemetry.
        telemetry::Span dos_span{"pe_loader.parse.headers.dos", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "pe_loader"};
        dos_span.attribute("recode.pe.parse.stage", "dos_header_and_e_lfanew");
        dos_span.attribute("recode.pe.parse.input_file_size", static_cast<std::int64_t>(reader_.bytes().size()));
        if (reader_.bytes().empty()) {
            return parse_failure<void>(ParseErrorCode::empty_input, 0, "The PE input is empty");
        }
        auto dos_size = reader_.require(0, 64, "DOS header");
        if (!dos_size) {
            return std::unexpected(dos_size.error());
        }

        // Keep DOS fixed-field reads uniform so the field offset and diagnostic stay tied to the same bytes.
        auto read_dos_u16 = [&](FileOffset offset, std::uint16_t& target,
                                std::string_view name) -> std::expected<void, ParseError> {
            auto value = reader_.u16(offset, name);
            if (!value) {
                return std::unexpected(value.error());
            }
            target = *value;
            return {};
        };
        auto read_dos_u32 = [&](FileOffset offset, std::uint32_t& target,
                                std::string_view name) -> std::expected<void, ParseError> {
            auto value = reader_.u32(offset, name);
            if (!value) {
                return std::unexpected(value.error());
            }
            target = *value;
            return {};
        };

        auto read = read_dos_u16(0x00, storage_.dos.e_magic, "DOS e_magic");
        if (!read) {
            return std::unexpected(read.error());
        }
        if (storage_.dos.e_magic != 0x5a4d) {
            return parse_failure<void>(ParseErrorCode::invalid_dos_signature, 0,
                                       "The DOS header does not begin with MZ");
        }
        const std::array<std::pair<FileOffset, std::uint16_t*>, 13> dos_fields = {{
            {0x02, &storage_.dos.e_cblp},
            {0x04, &storage_.dos.e_cp},
            {0x06, &storage_.dos.e_crlc},
            {0x08, &storage_.dos.e_cparhdr},
            {0x0a, &storage_.dos.e_minalloc},
            {0x0c, &storage_.dos.e_maxalloc},
            {0x0e, &storage_.dos.e_ss},
            {0x10, &storage_.dos.e_sp},
            {0x12, &storage_.dos.e_csum},
            {0x14, &storage_.dos.e_ip},
            {0x16, &storage_.dos.e_cs},
            {0x18, &storage_.dos.e_lfarlc},
            {0x1a, &storage_.dos.e_ovno},
        }};
        for (const auto& [offset, target] : dos_fields) {
            read = read_dos_u16(offset, *target, "DOS header field");
            if (!read) {
                return std::unexpected(read.error());
            }
        }
        for (std::size_t index = 0; index < std::size(storage_.dos.e_res); ++index) {
            read = read_dos_u16(0x1c + index * 2, storage_.dos.e_res[index], "DOS e_res");
            if (!read) {
                return std::unexpected(read.error());
            }
        }
        read = read_dos_u16(0x24, storage_.dos.e_oemid, "DOS e_oemid");
        if (!read) {
            return std::unexpected(read.error());
        }
        read = read_dos_u16(0x26, storage_.dos.e_oeminfo, "DOS e_oeminfo");
        if (!read) {
            return std::unexpected(read.error());
        }
        for (std::size_t index = 0; index < std::size(storage_.dos.e_res2); ++index) {
            read = read_dos_u16(0x28 + index * 2, storage_.dos.e_res2[index], "DOS e_res2");
            if (!read) {
                return std::unexpected(read.error());
            }
        }
        auto dos_offset = reader_.u32(0x3c, "DOS e_lfanew");
        if (!dos_offset) {
            return std::unexpected(dos_offset.error());
        }
        storage_.dos.e_lfanew = *dos_offset;
        nt_offset_ = storage_.dos.e_lfanew;
        // The fixed DOS header has already established at least 64 input bytes, so this subtraction is safe and
        // requires room for the four-byte signature before any NT-header decoder is entered.
        if (nt_offset_ < 64 || nt_offset_ > reader_.bytes().size() - 4) {
            return parse_failure<void>(ParseErrorCode::invalid_dos_offset, 0x3c,
                                       "DOS e_lfanew points outside the input");
        }
        dos_span.attribute("recode.pe.parse.e_lfanew_hex", parse_offset_hex(nt_offset_));
        dos_span.result("validated");

        if (options_.parse_rich_header) {
            auto rich = observe_stage("rich_header", [this] { return parse_rich_header(); });
            if (!rich) {
                return std::unexpected(rich.error());
            }
        } else {
            // Recording the skip category distinguishes an absent optional stage from a parser that forgot to run it.
            telemetry::Span rich_span{"pe_loader.parse.rich_header", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "pe_loader"};
            rich_span.result("disabled");
        }

        telemetry::Span nt_coff_span{"pe_loader.parse.headers.nt_coff", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "pe_loader"};
        nt_coff_span.attribute("recode.pe.parse.stage", "nt_signature_and_coff_header");
        auto signature = reader_.span(nt_offset_, 4, "PE signature");
        if (!signature) {
            return std::unexpected(signature.error());
        }
        if (std::memcmp(signature->data(), "PE\0\0", 4) != 0) {
            return parse_failure<void>(ParseErrorCode::invalid_pe_signature, nt_offset_,
                                       "The NT header does not begin with PE\\0\\0");
        }

        const FileOffset file_header_offset = nt_offset_ + 4;
        storage_.coff.file_offset = file_header_offset;
        auto coff_machine = reader_.u16(file_header_offset, "COFF machine");
        auto coff_sections = reader_.u16(file_header_offset + 2, "COFF section count");
        auto coff_timestamp = reader_.u32(file_header_offset + 4, "COFF timestamp");
        auto coff_symbols = reader_.u32(file_header_offset + 8, "COFF symbol pointer");
        auto coff_symbol_count = reader_.u32(file_header_offset + 12, "COFF symbol count");
        auto coff_optional_size = reader_.u16(file_header_offset + 16, "COFF optional size");
        auto coff_characteristics = reader_.u16(file_header_offset + 18, "COFF characteristics");
        if (!coff_machine || !coff_sections || !coff_timestamp || !coff_symbols || !coff_symbol_count ||
            !coff_optional_size || !coff_characteristics) {
            const ParseError* error = !coff_machine         ? &coff_machine.error()
                                      : !coff_sections      ? &coff_sections.error()
                                      : !coff_timestamp     ? &coff_timestamp.error()
                                      : !coff_symbols       ? &coff_symbols.error()
                                      : !coff_symbol_count  ? &coff_symbol_count.error()
                                      : !coff_optional_size ? &coff_optional_size.error()
                                                            : &coff_characteristics.error();
            return std::unexpected(*error);
        }
        storage_.coff.machine_raw = *coff_machine;
        storage_.coff.machine = decode_machine(*coff_machine);
        storage_.coff.number_of_sections = *coff_sections;
        storage_.coff.time_date_stamp = *coff_timestamp;
        storage_.coff.pointer_to_symbol_table = *coff_symbols;
        storage_.coff.number_of_symbols = *coff_symbol_count;
        storage_.coff.size_of_optional_header = *coff_optional_size;
        storage_.coff.characteristics = *coff_characteristics;
        nt_coff_span.attribute("recode.pe.machine", machine_name(storage_.coff.machine));
        nt_coff_span.attribute("recode.pe.section_count", static_cast<std::int64_t>(storage_.coff.number_of_sections));
        nt_coff_span.attribute("recode.pe.optional_header_size",
                               static_cast<std::int64_t>(storage_.coff.size_of_optional_header));
        nt_coff_span.result("validated");

        telemetry::Span optional_span{"pe_loader.parse.headers.optional", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "pe_loader"};
        optional_span.attribute("recode.pe.parse.stage", "pe32_or_pe32_plus_optional_header");
        const FileOffset optional_offset = file_header_offset + 20;
        storage_.optional.file_offset = optional_offset;
        storage_.optional.declared_size = storage_.coff.size_of_optional_header;
        auto optional_range =
            reader_.require(optional_offset, storage_.coff.size_of_optional_header, "optional header");
        if (!optional_range) {
            return std::unexpected(optional_range.error());
        }
        // Each optional-header accessor enforces the COFF-declared boundary before Reader checks the file boundary.
        auto optional_u16 = [&](std::uint64_t relative,
                                std::string_view name) -> std::expected<std::uint16_t, ParseError> {
            if (relative > storage_.coff.size_of_optional_header ||
                2 > storage_.coff.size_of_optional_header - relative) {
                return parse_failure<std::uint16_t>(ParseErrorCode::invalid_optional_header, optional_offset + relative,
                                                    std::string("Optional header lacks ") + std::string(name));
            }
            return reader_.u16(optional_offset + relative, name);
        };
        auto optional_u32 = [&](std::uint64_t relative,
                                std::string_view name) -> std::expected<std::uint32_t, ParseError> {
            if (relative > storage_.coff.size_of_optional_header ||
                4 > storage_.coff.size_of_optional_header - relative) {
                return parse_failure<std::uint32_t>(ParseErrorCode::invalid_optional_header, optional_offset + relative,
                                                    std::string("Optional header lacks ") + std::string(name));
            }
            return reader_.u32(optional_offset + relative, name);
        };
        auto optional_u64 = [&](std::uint64_t relative,
                                std::string_view name) -> std::expected<std::uint64_t, ParseError> {
            if (relative > storage_.coff.size_of_optional_header ||
                8 > storage_.coff.size_of_optional_header - relative) {
                return parse_failure<std::uint64_t>(ParseErrorCode::invalid_optional_header, optional_offset + relative,
                                                    std::string("Optional header lacks ") + std::string(name));
            }
            return reader_.u64(optional_offset + relative, name);
        };
        auto optional_byte = [&](std::uint64_t relative, std::string_view name) -> std::expected<Byte, ParseError> {
            if (relative >= storage_.coff.size_of_optional_header) {
                return parse_failure<Byte>(ParseErrorCode::invalid_optional_header, optional_offset + relative,
                                           std::string("Optional header lacks ") + std::string(name));
            }
            return reader_.u8(optional_offset + relative, name);
        };
        auto magic = optional_u16(0, "optional magic");
        if (!magic) {
            return std::unexpected(magic.error());
        }
        storage_.optional.magic = *magic;
        if (*magic != 0x10b && *magic != 0x20b) {
            return parse_failure<void>(ParseErrorCode::invalid_optional_header, optional_offset,
                                       "Optional header magic is neither PE32 nor PE32+");
        }
        storage_.optional.pe32_plus = *magic == 0x20b;
        // PE32 and PE32+ share early fields but place the directory array at different offsets and require different
        // fixed prefixes; validating the whole prefix prevents later field access from borrowing section-table bytes.
        const std::uint64_t minimum_optional_size = storage_.optional.pe32_plus ? 112 : 96;
        const std::uint64_t directory_offset = storage_.optional.pe32_plus ? 112 : 96;
        if (storage_.coff.size_of_optional_header < minimum_optional_size) {
            return parse_failure<void>(ParseErrorCode::invalid_optional_header, optional_offset,
                                       "Optional header is shorter than its fixed PE format");
        }

        auto linker_major = optional_byte(2, "major linker version");
        auto linker_minor = optional_byte(3, "minor linker version");
        auto size_code = optional_u32(4, "size of code");
        auto size_init = optional_u32(8, "size of initialized data");
        auto size_uninit = optional_u32(12, "size of uninitialized data");
        auto entry_point = optional_u32(16, "entry point");
        auto base_code = optional_u32(20, "base of code");
        auto section_alignment = optional_u32(32, "section alignment");
        auto file_alignment = optional_u32(36, "file alignment");
        auto major_os = optional_u16(40, "major OS version");
        auto minor_os = optional_u16(42, "minor OS version");
        auto major_image = optional_u16(44, "major image version");
        auto minor_image = optional_u16(46, "minor image version");
        auto major_subsystem = optional_u16(48, "major subsystem version");
        auto minor_subsystem = optional_u16(50, "minor subsystem version");
        auto win32_version = optional_u32(52, "Win32 version");
        auto size_image = optional_u32(56, "size of image");
        auto size_headers = optional_u32(60, "size of headers");
        auto checksum = optional_u32(64, "checksum");
        auto subsystem = optional_u16(68, "subsystem");
        auto dll_characteristics = optional_u16(70, "DLL characteristics");
        auto loader_flags = optional_u32(storage_.optional.pe32_plus ? 104 : 88, "loader flags");
        auto directory_count = optional_u32(storage_.optional.pe32_plus ? 108 : 92, "directory count");
        if (!linker_major || !linker_minor || !size_code || !size_init || !size_uninit || !entry_point || !base_code ||
            !section_alignment || !file_alignment || !major_os || !minor_os || !major_image || !minor_image ||
            !major_subsystem || !minor_subsystem || !win32_version || !size_image || !size_headers || !checksum ||
            !subsystem || !dll_characteristics || !loader_flags || !directory_count) {
            const ParseError* error = !linker_major          ? &linker_major.error()
                                      : !linker_minor        ? &linker_minor.error()
                                      : !size_code           ? &size_code.error()
                                      : !size_init           ? &size_init.error()
                                      : !size_uninit         ? &size_uninit.error()
                                      : !entry_point         ? &entry_point.error()
                                      : !base_code           ? &base_code.error()
                                      : !section_alignment   ? &section_alignment.error()
                                      : !file_alignment      ? &file_alignment.error()
                                      : !major_os            ? &major_os.error()
                                      : !minor_os            ? &minor_os.error()
                                      : !major_image         ? &major_image.error()
                                      : !minor_image         ? &minor_image.error()
                                      : !major_subsystem     ? &major_subsystem.error()
                                      : !minor_subsystem     ? &minor_subsystem.error()
                                      : !win32_version       ? &win32_version.error()
                                      : !size_image          ? &size_image.error()
                                      : !size_headers        ? &size_headers.error()
                                      : !checksum            ? &checksum.error()
                                      : !subsystem           ? &subsystem.error()
                                      : !dll_characteristics ? &dll_characteristics.error()
                                      : !loader_flags        ? &loader_flags.error()
                                                             : &directory_count.error();
            return std::unexpected(*error);
        }
        storage_.optional.major_linker_version = *linker_major;
        storage_.optional.minor_linker_version = *linker_minor;
        storage_.optional.size_of_code = *size_code;
        storage_.optional.size_of_initialized_data = *size_init;
        storage_.optional.size_of_uninitialized_data = *size_uninit;
        storage_.optional.address_of_entry_point = *entry_point;
        storage_.optional.base_of_code = *base_code;
        storage_.optional.section_alignment = *section_alignment;
        storage_.optional.file_alignment = *file_alignment;
        storage_.optional.major_operating_system_version = *major_os;
        storage_.optional.minor_operating_system_version = *minor_os;
        storage_.optional.major_image_version = *major_image;
        storage_.optional.minor_image_version = *minor_image;
        storage_.optional.major_subsystem_version = *major_subsystem;
        storage_.optional.minor_subsystem_version = *minor_subsystem;
        storage_.optional.win32_version_value = *win32_version;
        storage_.optional.size_of_image = *size_image;
        storage_.optional.size_of_headers = *size_headers;
        storage_.optional.check_sum = *checksum;
        storage_.optional.subsystem = *subsystem;
        storage_.optional.dll_characteristics = *dll_characteristics;
        storage_.optional.loader_flags = *loader_flags;
        storage_.optional.number_of_rva_and_sizes = *directory_count;
        optional_span.attribute("recode.pe.format", storage_.optional.pe32_plus ? "pe32_plus" : "pe32");
        optional_span.attribute("recode.pe.pointer_width_bytes", storage_.optional.pe32_plus ? std::int64_t{8}
                                                                                              : std::int64_t{4});
        optional_span.attribute("recode.pe.image_base_hex", parse_offset_hex(storage_.optional.image_base));
        optional_span.attribute("recode.pe.entry_rva_hex", parse_offset_hex(storage_.optional.address_of_entry_point));
        optional_span.attribute("recode.pe.section_alignment", static_cast<std::int64_t>(storage_.optional.section_alignment));
        optional_span.attribute("recode.pe.file_alignment", static_cast<std::int64_t>(storage_.optional.file_alignment));
        optional_span.attribute("recode.pe.declared_image_size", static_cast<std::int64_t>(storage_.optional.size_of_image));

        if (storage_.optional.pe32_plus) {
            auto image_base = optional_u64(24, "PE32+ image base");
            auto stack_reserve = optional_u64(72, "PE32+ stack reserve");
            auto stack_commit = optional_u64(80, "PE32+ stack commit");
            auto heap_reserve = optional_u64(88, "PE32+ heap reserve");
            auto heap_commit = optional_u64(96, "PE32+ heap commit");
            if (!image_base || !stack_reserve || !stack_commit || !heap_reserve || !heap_commit) {
                const ParseError* error = !image_base      ? &image_base.error()
                                          : !stack_reserve ? &stack_reserve.error()
                                          : !stack_commit  ? &stack_commit.error()
                                          : !heap_reserve  ? &heap_reserve.error()
                                                           : &heap_commit.error();
                return std::unexpected(*error);
            }
            storage_.optional.image_base = *image_base;
            storage_.optional.size_of_stack_reserve = *stack_reserve;
            storage_.optional.size_of_stack_commit = *stack_commit;
            storage_.optional.size_of_heap_reserve = *heap_reserve;
            storage_.optional.size_of_heap_commit = *heap_commit;
        } else {
            auto base_data = optional_u32(24, "PE32 base of data");
            auto image_base = optional_u32(28, "PE32 image base");
            auto stack_reserve = optional_u32(72, "PE32 stack reserve");
            auto stack_commit = optional_u32(76, "PE32 stack commit");
            auto heap_reserve = optional_u32(80, "PE32 heap reserve");
            auto heap_commit = optional_u32(84, "PE32 heap commit");
            if (!base_data || !image_base || !stack_reserve || !stack_commit || !heap_reserve || !heap_commit) {
                const ParseError* error = !base_data       ? &base_data.error()
                                          : !image_base    ? &image_base.error()
                                          : !stack_reserve ? &stack_reserve.error()
                                          : !stack_commit  ? &stack_commit.error()
                                          : !heap_reserve  ? &heap_reserve.error()
                                                           : &heap_commit.error();
                return std::unexpected(*error);
            }
            storage_.optional.base_of_data = *base_data;
            storage_.optional.image_base = *image_base;
            storage_.optional.size_of_stack_reserve = *stack_reserve;
            storage_.optional.size_of_stack_commit = *stack_commit;
            storage_.optional.size_of_heap_reserve = *heap_reserve;
            storage_.optional.size_of_heap_commit = *heap_commit;
        }
        const auto section_alignment_value = storage_.optional.section_alignment;
        const auto file_alignment_value = storage_.optional.file_alignment;
        const auto alignment_power_of_two = [](std::uint32_t value) {
            return value != 0 && (value & (value - 1U)) == 0;
        };
        // Alignment must be nonzero and power-of-two for checked rounding; small SectionAlignment images require
        // equal file alignment because the loader places raw bytes directly at those sub-page boundaries.
        if (!alignment_power_of_two(section_alignment_value) || !alignment_power_of_two(file_alignment_value) ||
            file_alignment_value > 0x10000 ||
            (section_alignment_value < 0x1000 && section_alignment_value != file_alignment_value)) {
            return parse_failure<void>(ParseErrorCode::invalid_alignment, optional_offset,
                                       "PE alignments must be powers of two and mutually compatible");
        }
        if (storage_.optional.size_of_image == 0 || storage_.optional.size_of_image > options_.maximum_image_size ||
            storage_.optional.size_of_headers > storage_.optional.size_of_image ||
            storage_.optional.size_of_headers == 0) {
            return parse_failure<void>(ParseErrorCode::invalid_image_size, optional_offset + 56,
                                       "PE image or header size is outside configured limits");
        }
        // Later address getters add any in-image RVA to ImageBase, so validating the full image extent once makes
        // those per-entry additions safe after each RVA has been checked against SizeOfImage.
        if (add_overflow(storage_.optional.image_base, storage_.optional.size_of_image)) {
            return parse_failure<void>(ParseErrorCode::invalid_image_size, optional_offset + 24,
                                       "Image base plus image size overflows a virtual address");
        }
        if (storage_.optional.number_of_rva_and_sizes > options_.maximum_directory_entries) {
            return parse_failure<void>(ParseErrorCode::limit_exceeded,
                                       optional_offset + (storage_.optional.pe32_plus ? 108 : 92),
                                       "PE declares too many data directories");
        }
        const auto maximum_directories =
            (static_cast<std::uint64_t>(storage_.coff.size_of_optional_header) - directory_offset) / 8;
        if (storage_.optional.number_of_rva_and_sizes > maximum_directories) {
            return parse_failure<void>(ParseErrorCode::invalid_optional_header, optional_offset + directory_offset,
                                       "Data-directory count exceeds optional-header storage");
        }
        telemetry::Span directory_slots_span{"pe_loader.parse.headers.directory_slots", telemetry::current_operation_id(),
                                             telemetry::SpanKind::internal, "pe_loader"};
        directory_slots_span.attribute("recode.pe.parse.declared_directory_count",
                                       static_cast<std::int64_t>(storage_.optional.number_of_rva_and_sizes));
        storage_.directories.reserve(storage_.optional.number_of_rva_and_sizes);
        storage_.optional.data_directories.reserve(storage_.optional.number_of_rva_and_sizes);
        for (std::uint32_t index = 0; index < storage_.optional.number_of_rva_and_sizes; ++index) {
            auto rva = optional_u32(directory_offset + static_cast<std::uint64_t>(index) * 8, "directory RVA");
            auto size = optional_u32(directory_offset + static_cast<std::uint64_t>(index) * 8 + 4, "directory size");
            if (!rva || !size) {
                return std::unexpected(!rva ? rva.error() : size.error());
            }
            DataDirectory data_directory;
            data_directory.index_raw = index;
            data_directory.index = index < 16 ? static_cast<DirectoryIndex>(index) : DirectoryIndex::reserved;
            data_directory.rva = *rva;
            data_directory.size = *size;
            if (data_directory.index == DirectoryIndex::security && data_directory.size != 0) {
                // SECURITY is the one standard directory whose address is a file pointer, so validate it against
                // file length here instead of applying the ordinary image-RVA checks used during directory parsing.
                if (!valid_range(data_directory.rva, data_directory.size, reader_.bytes().size())) {
                    return parse_failure<void>(ParseErrorCode::invalid_directory,
                                               optional_offset + directory_offset + index * 8,
                                               "Security directory file range is outside the input");
                }
                data_directory.address_is_file_offset = true;
                data_directory.file_offset = data_directory.rva;
            }
            storage_.directories.push_back(data_directory);
            storage_.optional.data_directories.push_back(data_directory);
        }
        directory_slots_span.attribute("recode.pe.parse.decoded_directory_count",
                                       static_cast<std::int64_t>(storage_.directories.size()));
        directory_slots_span.result("decoded");
        optional_span.result("validated");

        telemetry::Span section_table_span{"pe_loader.parse.headers.section_table", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "pe_loader"};
        section_table_span.attribute("recode.pe.parse.declared_section_count",
                                     static_cast<std::int64_t>(storage_.coff.number_of_sections));
        const FileOffset section_table_offset = optional_offset + storage_.coff.size_of_optional_header;
        const auto section_table_size = static_cast<std::uint64_t>(storage_.coff.number_of_sections) * 40;
        if (multiply_overflow(storage_.coff.number_of_sections, 40) ||
            !valid_range(section_table_offset, section_table_size, reader_.bytes().size())) {
            return parse_failure<void>(ParseErrorCode::invalid_section_table, section_table_offset,
                                       "Section table is truncated or overflows the input");
        }
        storage_.sections.reserve(storage_.coff.number_of_sections);
        for (std::size_t index = 0; index < storage_.coff.number_of_sections; ++index) {
            const FileOffset section_offset = section_table_offset + index * 40;
            auto section_bytes = reader_.span(section_offset, 40, "section header");
            if (!section_bytes) {
                return std::unexpected(section_bytes.error());
            }
            Section section;
            section.index = index;
            section.name = section_name(section_bytes->first(8));
            auto virtual_size = reader_.u32(section_offset + 8, "section virtual size");
            auto virtual_address = reader_.u32(section_offset + 12, "section RVA");
            auto raw_size = reader_.u32(section_offset + 16, "section raw size");
            auto raw_offset = reader_.u32(section_offset + 20, "section raw offset");
            auto relocations = reader_.u32(section_offset + 24, "section relocation pointer");
            auto line_numbers = reader_.u32(section_offset + 28, "section line pointer");
            auto relocation_count = reader_.u16(section_offset + 32, "section relocation count");
            auto line_count = reader_.u16(section_offset + 34, "section line count");
            auto characteristics = reader_.u32(section_offset + 36, "section characteristics");
            if (!virtual_size || !virtual_address || !raw_size || !raw_offset || !relocations || !line_numbers ||
                !relocation_count || !line_count || !characteristics) {
                return std::unexpected(!virtual_size       ? virtual_size.error()
                                       : !virtual_address  ? virtual_address.error()
                                       : !raw_size         ? raw_size.error()
                                       : !raw_offset       ? raw_offset.error()
                                       : !relocations      ? relocations.error()
                                       : !line_numbers     ? line_numbers.error()
                                       : !relocation_count ? relocation_count.error()
                                       : !line_count       ? line_count.error()
                                                           : characteristics.error());
            }
            section.virtual_size = *virtual_size;
            section.virtual_address = *virtual_address;
            section.raw_size = *raw_size;
            section.raw_offset = *raw_offset;
            section.pointer_to_relocations = *relocations;
            section.pointer_to_line_numbers = *line_numbers;
            section.number_of_relocations = *relocation_count;
            section.number_of_line_numbers = *line_count;
            section.characteristics = *characteristics;
            const auto virtual_extent_source = section.virtual_size != 0 ? section.virtual_size : section.raw_size;
            const auto aligned_virtual_address = align_up_checked(section.virtual_address, section_alignment_value);
            const auto aligned_virtual_size = align_up_checked(virtual_extent_source, section_alignment_value);
            if (!aligned_virtual_address || !aligned_virtual_size ||
                *aligned_virtual_address > std::numeric_limits<std::uint32_t>::max() ||
                *aligned_virtual_size > std::numeric_limits<std::uint32_t>::max()) {
                return parse_failure<void>(ParseErrorCode::invalid_section_range, section_offset + 8,
                                           "Section virtual extent cannot be represented safely");
            }
            section.aligned_virtual_address = static_cast<Rva>(*aligned_virtual_address);
            section.virtual_extent = static_cast<std::uint32_t>(*aligned_virtual_size);
            // Analyzer integration uses each section's unrounded mapped extent. Keep SectionAlignment padding
            // separately for overlap detection so it does not become addressable image data by accident.
            section.loaded_size = std::max(section.virtual_size, section.raw_size);
            if (section.raw_size != 0 && section.raw_offset < storage_.optional.size_of_headers) {
                return parse_failure<void>(ParseErrorCode::invalid_section_range, section_offset + 20,
                                           "Section raw bytes overlap the PE header area");
            }
            if (section.raw_size != 0 && section.raw_offset < reader_.bytes().size()) {
                // A short final raw range is retained only to the bytes physically available; range checks above
                // still reject a section that claims data overlapping headers or outside its virtual image extent.
                section.file_backed_size = static_cast<std::uint32_t>(
                    std::min<std::uint64_t>(section.raw_size, reader_.bytes().size() - section.raw_offset));
            }
            // Some analyzed binaries end SizeOfImage at the final section's unrounded end and omit only its
            // SectionAlignment padding. Bound every byte this loader actually maps, while retaining virtual_extent
            // below for overlap checks; rejecting unused final padding would prevent analysis of those images.
            if (section.loaded_size != 0 &&
                (section.aligned_virtual_address > storage_.optional.size_of_image ||
                 section.loaded_size > storage_.optional.size_of_image - section.aligned_virtual_address)) {
                return parse_failure<void>(ParseErrorCode::invalid_section_range, section_offset + 16,
                                           "Section memory block is outside SizeOfImage");
            }
            storage_.sections.push_back(std::move(section));
        }
        for (std::size_t left = 0; left < storage_.sections.size(); ++left) {
            const auto& first = storage_.sections[left];
            if (first.virtual_extent != 0 && first.aligned_virtual_address < storage_.optional.size_of_headers &&
                first.virtual_extent > storage_.optional.size_of_headers - first.aligned_virtual_address) {
                return parse_failure<void>(ParseErrorCode::invalid_section_range, first.virtual_address,
                                           "Section virtual range overlaps PE headers");
            }
            for (std::size_t right = left + 1; right < storage_.sections.size(); ++right) {
                const auto& second = storage_.sections[right];
                const auto first_virtual_end =
                    static_cast<std::uint64_t>(first.aligned_virtual_address) + first.virtual_extent;
                const auto second_virtual_end =
                    static_cast<std::uint64_t>(second.aligned_virtual_address) + second.virtual_extent;
                const bool virtual_overlap =
                    first.virtual_extent != 0 && second.virtual_extent != 0 &&
                    static_cast<std::uint64_t>(first.aligned_virtual_address) < second_virtual_end &&
                    static_cast<std::uint64_t>(second.aligned_virtual_address) < first_virtual_end;
                const auto first_raw_end = first.raw_offset + first.raw_size;
                const auto second_raw_end = second.raw_offset + second.raw_size;
                const bool raw_overlap = first.raw_size != 0 && second.raw_size != 0 &&
                                         first.raw_offset < second_raw_end && second.raw_offset < first_raw_end;
                // Check both address spaces: distinct RVAs can still alias the same source bytes, and non-overlapping
                // file extents can still compete for the same loaded-image region after alignment.
                if (virtual_overlap || raw_overlap) {
                    return parse_failure<void>(ParseErrorCode::invalid_section_range, first.virtual_address,
                                               "PE sections overlap in virtual or raw file space");
                }
            }
        }
        for (auto& data_directory : storage_.directories) {
            if (data_directory.size == 0) {
                continue;
            }
            if (data_directory.index != DirectoryIndex::security) {
                data_directory.file_offset = raw_offset_for_rva(data_directory.rva);
            }
        }
        storage_.optional.data_directories = storage_.directories;
        section_table_span.attribute("recode.pe.parse.decoded_section_count",
                                     static_cast<std::int64_t>(storage_.sections.size()));
        section_table_span.result("validated");
        return {};
    }

    // Related source: ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/RichHeader.java
    /// Decodes the optional Rich header between DOS and NT headers.
    /// @return Success when no usable Rich candidate exists or when a candidate's bounds, markers, mask, and records
    /// validate. Failure: Returns a parse error when a candidate reaches a bounded file read that is truncated.
    /// @post Sets `storage_.rich` only after the region has been completely decoded.
    [[nodiscard]] std::expected<void, ParseError> parse_rich_header() {
        const auto bytes = reader_.bytes();
        const FileOffset search_begin = 64;
        if (nt_offset_ <= search_begin + 8 || nt_offset_ > bytes.size()) {
            return {};
        }
        const auto begin = bytes.begin() + static_cast<std::ptrdiff_t>(search_begin);
        // Rich metadata is conventionally near the DOS header; retain the bounded 100-DWORD search instead of
        // scanning arbitrary DOS-stub contents for marker-like bytes.
        const auto scan_end = std::min<FileOffset>(nt_offset_, search_begin + 100U * 4U);
        const auto end = bytes.begin() + static_cast<std::ptrdiff_t>(scan_end);
        constexpr std::array<Byte, 4> rich_signature = {'R', 'i', 'c', 'h'};
        auto rich_magic = std::search(begin, end, rich_signature.begin(), rich_signature.end());
        if (rich_magic == end || std::distance(begin, rich_magic) < 16) {
            // Rich is optional toolchain metadata; absence or a marker too close to the DOS header leaves PE parsing
            // valid.
            return {};
        }
        const FileOffset rich_end = static_cast<FileOffset>(std::distance(bytes.begin(), rich_magic));
        auto mask = reader_.u32(rich_end + 4, "Rich mask");
        if (!mask) {
            return std::unexpected(mask.error());
        }
        FileOffset dans = rich_end;
        bool found_dans = false;
        for (FileOffset candidate = search_begin; candidate + 4 <= rich_end; candidate += 4) {
            auto value = reader_.u32(candidate, "Rich signature search");
            if (value && *value == (0x536e6144U ^ *mask)) {
                dans = candidate;
                found_dans = true;
                break;
            }
        }
        if (!found_dans || rich_end + 8 > nt_offset_ || rich_end < dans + 16) {
            // A Rich signature without a consistent DanS prefix is not trusted as a decoded record table.
            return {};
        }
        // Related source: ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/RichTable.java
        // RichTable.java requires DanS followed by three mask-encoded zero DWORDs.
        for (FileOffset padding_offset = dans + 4; padding_offset < dans + 16; padding_offset += 4) {
            auto padding = reader_.u32(padding_offset, "Rich padding");
            if (!padding || (*padding ^ *mask) != 0) {
                // The mask-protected padding words are part of the format signature; reject this candidate rather
                // than expose records from unrelated DOS-stub bytes.
                return {};
            }
        }
        if ((rich_end - (dans + 16)) % 8 != 0) {
            return {};
        }
        RichHeader rich;
        rich.offset = dans;
        rich.size = static_cast<std::uint32_t>(rich_end + 8 - dans);
        rich.mask = *mask;
        for (FileOffset record_offset = dans + 16; record_offset + 8 <= rich_end; record_offset += 8) {
            auto encoded_id = reader_.u32(record_offset, "Rich component ID");
            auto encoded_count = reader_.u32(record_offset + 4, "Rich object count");
            if (!encoded_id || !encoded_count) {
                return std::unexpected(!encoded_id ? encoded_id.error() : encoded_count.error());
            }
            const std::uint32_t component_id = *encoded_id ^ *mask;
            const std::uint32_t object_count = *encoded_count ^ *mask;
            rich.records.push_back(RichRecord{component_id, static_cast<std::uint16_t>(component_id >> 16U),
                                              static_cast<std::uint16_t>(component_id & 0xffffU), object_count});
        }
        storage_.rich = std::move(rich);
        return {};
    }

    /// Builds the zero-filled image and section/header memory regions.
    /// @return Success after the validated headers and file-backed section bytes fit in the allocated image.
    /// Failure: Returns an image-size/section error if allocation bounds, overlapping placement, or source ranges fail.
    /// @post Creates `mapped_image` and effective region permissions without applying relocations or imports.
    [[nodiscard]] std::expected<void, ParseError> map_image() {
        try {
            storage_.mapped_image.assign(storage_.optional.size_of_image, Byte{0});
        } catch (const std::bad_alloc&) {
            return parse_failure<void>(ParseErrorCode::limit_exceeded, storage_.optional.size_of_image,
                                       "Unable to allocate the declared PE image size");
        }
        const auto header_size = static_cast<std::size_t>(storage_.optional.size_of_headers);
        const auto copied_header_size = std::min<std::size_t>(header_size, reader_.bytes().size());
        std::copy_n(reader_.bytes().begin(), copied_header_size, storage_.mapped_image.begin());
        // Retain the optional header's full extent as one mapped region; bytes absent from the source remain zero
        // because the destination image was initialized before copying.
        storage_.memory_regions.push_back(MemoryRegion{"Headers", storage_.optional.image_base,
                                                       storage_.optional.size_of_headers, true, false, false, true,
                                                       true, std::nullopt});
        for (const auto& section : storage_.sections) {
            if (section.loaded_size == 0) {
                // Empty sections have no addressable memory and therefore must not create zero-length regions.
                continue;
            }
            auto destination = storage_.mapped_image.begin() + section.aligned_virtual_address;
            if (section.file_backed_size != 0) {
                const auto source = reader_.bytes().begin() + static_cast<std::ptrdiff_t>(section.raw_offset);
                std::copy_n(source, section.file_backed_size, destination);
            }
            storage_.memory_regions.push_back(MemoryRegion{
                section.name, storage_.optional.image_base + section.aligned_virtual_address, section.loaded_size,
                (section.characteristics & section_characteristics::memory_read) != 0,
                (section.characteristics & section_characteristics::memory_write) != 0,
                (section.characteristics & section_characteristics::memory_execute) != 0, true, false, section.index});
        }
        try {
            auto& region_order = storage_.memory_region_indices_by_start;
            region_order.resize(storage_.memory_regions.size());
            std::iota(region_order.begin(), region_order.end(), std::size_t{});
        } catch (const std::bad_alloc&) {
            return parse_failure<void>(ParseErrorCode::limit_exceeded, storage_.memory_regions.size(),
                                       "Unable to allocate the mapped-region lookup index");
        }
        // PE validation rejects virtual overlap before mapping, so one predecessor in this sorted side index is the
        // complete ownership test while the public region vector remains in header/section-table order.
        std::ranges::sort(storage_.memory_region_indices_by_start, [this](std::size_t left, std::size_t right) {
            const auto& left_region = storage_.memory_regions[left];
            const auto& right_region = storage_.memory_regions[right];
            return std::tie(left_region.start, left) < std::tie(right_region.start, right);
        });
        return {};
    }

    /// Parses every supported PE directory present in the optional header.
    /// @return Success after all populated supported directories are either decoded or accepted in relaxed mode.
    /// Failure: In strict mode, returns the first directory failure; relaxed mode stores it and continues.
    /// @post Updates directory-derived storage and marks tolerated failures as a partial parse.
    [[nodiscard]] std::expected<void, ParseError> parse_directories() {
        telemetry::Span dispatch_span{"pe_loader.parse.directory_dispatch", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "pe_loader"};
        dispatch_span.attribute("recode.pe.parse.strict", options_.strict);
        // Preserve upstream dependency order: load-config can reveal CHPE metadata that changes how exception rows
        // are decoded, so it must run before the exception parser consults that state.
        const std::array<std::pair<DirectoryIndex, std::expected<void, ParseError> (Parser::*)(const DataDirectory&)>,
                         15>
            parsers = {{
                {DirectoryIndex::export_table, &Parser::parse_exports},
                {DirectoryIndex::import_table, &Parser::parse_imports},
                {DirectoryIndex::resource_table, &Parser::parse_resources},
                // Ghidra parses load-config before exceptions so x86 CHPE metadata can select ARM rows.
                {DirectoryIndex::load_config, &Parser::parse_load_config},
                {DirectoryIndex::exception_table, &Parser::parse_exceptions},
                {DirectoryIndex::security, &Parser::parse_security},
                {DirectoryIndex::base_relocation_table, &Parser::parse_relocations},
                {DirectoryIndex::debug, &Parser::parse_debug},
                {DirectoryIndex::tls_table, &Parser::parse_tls},
                {DirectoryIndex::bound_import, &Parser::parse_bound_imports},
                {DirectoryIndex::delay_import, &Parser::parse_delay_imports},
                {DirectoryIndex::clr_runtime_header, &Parser::parse_clr},
                {DirectoryIndex::architecture, &Parser::parse_architecture},
                {DirectoryIndex::global_pointer, &Parser::parse_global_pointer},
                {DirectoryIndex::import_address_table, &Parser::parse_iat},
            }};
        std::size_t absent_count = 0;
        std::size_t empty_count = 0;
        std::size_t present_count = 0;
        std::size_t out_of_image_count = 0;
        std::size_t partial_count = 0;
        for (const auto& [index, parser] : parsers) {
            const auto* data_directory = directory(index);
            // A global-pointer slot can carry a meaningful RVA even with Size == 0; table-like slots need a payload
            // extent, and an all-zero address denotes an absent optional directory.
            const bool global_pointer_without_payload =
                index == DirectoryIndex::global_pointer && data_directory != nullptr && data_directory->rva != 0;
            if (data_directory == nullptr || data_directory->rva == 0 || parser == nullptr) {
                ++absent_count;
                const std::string name{directory_name(index)};
                const std::array fields{telemetry::Field{"recode.pe.directory.name", name},
                                        telemetry::Field{"recode.pe.directory.result", std::string{"absent"}}};
                dispatch_span.event("directory_skipped", fields);
                continue;
            }
            if (data_directory->size == 0 && !global_pointer_without_payload) {
                ++empty_count;
                const std::string name{directory_name(index)};
                const std::array fields{telemetry::Field{"recode.pe.directory.name", name},
                                        telemetry::Field{"recode.pe.directory.result", std::string{"empty"}}};
                dispatch_span.event("directory_skipped", fields);
                continue;
            }
            const std::string directory_display{directory_name(index)};
            telemetry::Span directory_span{"pe_loader.parse.directory." + directory_display,
                                           telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                           "pe_loader"};
            directory_span.attribute("recode.pe.directory.name", directory_display);
            directory_span.attribute("recode.pe.directory.index", static_cast<std::int64_t>(index));
            directory_span.attribute("recode.pe.directory.rva", static_cast<std::int64_t>(data_directory->rva));
            directory_span.attribute("recode.pe.directory.rva_hex", parse_offset_hex(data_directory->rva));
            directory_span.attribute("recode.pe.directory.size", static_cast<std::int64_t>(data_directory->size));
            directory_span.attribute("recode.pe.directory.offset_kind",
                                     data_directory->address_is_file_offset ? "file_offset" : "rva");
            directory_span.attribute("recode.pe.directory.strict", options_.strict);
            ++present_count;
            if (index != DirectoryIndex::security &&
                (data_directory->rva >= storage_.optional.size_of_image ||
                 data_directory->size > storage_.optional.size_of_image - data_directory->rva)) {
                ParseError error{ParseErrorCode::invalid_directory, data_directory->rva,
                                 std::string(directory_name(index)) + " exceeds SizeOfImage"};
                ++out_of_image_count;
                record_parse_error(directory_span, error, "directory_range",
                                   data_directory->address_is_file_offset ? "file_offset" : "rva");
                directory_span.fail("PE directory range exceeds the declared image");
                if (options_.strict) {
                    directory_span.result("error");
                    dispatch_span.attribute("recode.pe.directory.absent_count", static_cast<std::int64_t>(absent_count));
                    dispatch_span.attribute("recode.pe.directory.empty_count", static_cast<std::int64_t>(empty_count));
                    dispatch_span.attribute("recode.pe.directory.present_count", static_cast<std::int64_t>(present_count));
                    dispatch_span.attribute("recode.pe.directory.out_of_image_count",
                                            static_cast<std::int64_t>(out_of_image_count));
                    return std::unexpected(std::move(error));
                }
                // Relaxed parsing preserves independent directories after one malformed slot while making the
                // incomplete status explicit through a retained diagnostic.
                record_partial(std::move(error));
                ++partial_count;
                directory_span.result("partial");
                continue;
            }
            const std::size_t record_count_before = directory_record_count(index);
            auto result = (this->*parser)(*data_directory);
            record_directory_metrics(directory_span, index);
            if (index == DirectoryIndex::resource_table) {
                directory_span.attribute("recode.pe.resource.node_count",
                                         static_cast<std::int64_t>(resource_node_count_));
                directory_span.attribute("recode.pe.resource.depth_limit_rejection_count",
                                         static_cast<std::int64_t>(resource_depth_rejection_count_));
                directory_span.attribute("recode.pe.resource.cycle_rejection_count",
                                         static_cast<std::int64_t>(resource_cycle_rejection_count_));
            }
            if (!result) {
                record_parse_error(directory_span, result.error(), "directory_parse",
                                   data_directory->address_is_file_offset ? "file_offset" : "rva");
                directory_span.fail("PE directory parser rejected its declared range");
                if (options_.strict) {
                    directory_span.result("error");
                    dispatch_span.attribute("recode.pe.directory.absent_count", static_cast<std::int64_t>(absent_count));
                    dispatch_span.attribute("recode.pe.directory.empty_count", static_cast<std::int64_t>(empty_count));
                    dispatch_span.attribute("recode.pe.directory.present_count", static_cast<std::int64_t>(present_count));
                    dispatch_span.attribute("recode.pe.directory.out_of_image_count",
                                            static_cast<std::int64_t>(out_of_image_count));
                    dispatch_span.attribute("recode.pe.directory.partial_count", static_cast<std::int64_t>(partial_count));
                    return std::unexpected(result.error());
                }
                record_partial(result.error());
                ++partial_count;
                directory_span.result("partial");
            } else {
                directory_span.result("ok");
            }
            directory_span.attribute("recode.pe.directory.record_count",
                                     static_cast<std::int64_t>(directory_record_count(index) - record_count_before));
        }
        dispatch_span.attribute("recode.pe.directory.absent_count", static_cast<std::int64_t>(absent_count));
        dispatch_span.attribute("recode.pe.directory.empty_count", static_cast<std::int64_t>(empty_count));
        dispatch_span.attribute("recode.pe.directory.present_count", static_cast<std::int64_t>(present_count));
        dispatch_span.attribute("recode.pe.directory.out_of_image_count", static_cast<std::int64_t>(out_of_image_count));
        dispatch_span.attribute("recode.pe.directory.partial_count", static_cast<std::int64_t>(partial_count));
        dispatch_span.result(partial_count == 0 ? "complete" : "partial");
        return {};
    }

    /// Counts the aggregate records produced by one directory family without exposing record contents.
    /// @param index Directory kind whose current output collection is summarized.
    /// @return Stable record count for that directory, including nested symbols or relocation entries where relevant.
    [[nodiscard]] std::size_t directory_record_count(DirectoryIndex index) const {
        switch (index) {
            case DirectoryIndex::export_table:
                return storage_.exported_symbols.size();
            case DirectoryIndex::import_table: {
                std::size_t count = 0;
                for (const auto& descriptor : storage_.imports) {
                    count += descriptor.symbols.size();
                }
                return count;
            }
            case DirectoryIndex::resource_table:
                return storage_.resources ? storage_.resources->leaves.size() : 0U;
            case DirectoryIndex::load_config:
                return storage_.load_config ? 1U : 0U;
            case DirectoryIndex::exception_table:
                return storage_.exception_functions.size();
            case DirectoryIndex::security:
                return storage_.certificates.size();
            case DirectoryIndex::base_relocation_table: {
                std::size_t count = 0;
                for (const auto& block : storage_.relocations) {
                    count += block.entries.size();
                }
                return count;
            }
            case DirectoryIndex::debug:
                return storage_.debug_entries.size();
            case DirectoryIndex::tls_table:
                return storage_.tls ? storage_.tls->callback_addresses.size() : 0U;
            case DirectoryIndex::bound_import:
                return storage_.bound_imports.size();
            case DirectoryIndex::delay_import:
                return storage_.delay_imports.size();
            case DirectoryIndex::clr_runtime_header:
                return storage_.clr_header ? 1U : 0U;
            case DirectoryIndex::architecture:
                return storage_.architecture_directory ? 1U : 0U;
            case DirectoryIndex::global_pointer:
                return storage_.global_pointer_directory ? 1U : 0U;
            case DirectoryIndex::import_address_table:
                return storage_.iat_entries.size();
            case DirectoryIndex::reserved:
                return 0U;
        }
        return 0U;
    }

    /// Records metadata-only details specific to one populated directory without exposing record names or payloads.
    /// @param span Directory child span receiving bounded counts and format categories.
    /// @param index Directory family whose parsed output is summarized.
    void record_directory_metrics(telemetry::Span& span, DirectoryIndex index) const {
        if (index == DirectoryIndex::export_table) {
            std::size_t unnamed = 0;
            std::size_t zero_targets = 0;
            std::size_t executable_targets = 0;
            std::size_t data_targets = 0;
            std::size_t unmapped_targets = 0;
            for (const auto& symbol : storage_.exported_symbols) {
                unnamed += symbol.name ? 0U : 1U;
                if (symbol.address_rva == 0U) {
                    ++zero_targets;
                    continue;
                }
                if (symbol.forwarded) {
                    continue;
                }
                const auto region = std::ranges::find_if(storage_.memory_regions, [&](const MemoryRegion& candidate) {
                    return symbol.address_va >= candidate.start && symbol.address_va - candidate.start < candidate.size;
                });
                if (region == storage_.memory_regions.end()) {
                    ++unmapped_targets;
                } else if (region->executable) {
                    ++executable_targets;
                } else {
                    ++data_targets;
                }
            }
            span.attribute("recode.pe.exports.function_table_entries",
                           static_cast<std::int64_t>(storage_.exports ? storage_.exports->number_of_functions : 0U));
            span.attribute("recode.pe.exports.name_table_entries",
                           static_cast<std::int64_t>(storage_.exports ? storage_.exports->number_of_names : 0U));
            span.attribute("recode.pe.exports.unnamed_count", static_cast<std::int64_t>(unnamed));
            span.attribute("recode.pe.exports.zero_target_count", static_cast<std::int64_t>(zero_targets));
            span.attribute("recode.pe.exports.forwarded_count", static_cast<std::int64_t>(std::ranges::count_if(
                               storage_.exported_symbols, [](const auto& item) { return item.forwarded; })));
            span.attribute("recode.pe.exports.executable_target_count", static_cast<std::int64_t>(executable_targets));
            span.attribute("recode.pe.exports.data_target_count", static_cast<std::int64_t>(data_targets));
            span.attribute("recode.pe.exports.unmapped_target_count", static_cast<std::int64_t>(unmapped_targets));
        } else if (index == DirectoryIndex::import_table) {
            std::size_t named = 0;
            std::size_t ordinal = 0;
            std::size_t fallback_lookup_tables = 0;
            std::size_t bound_descriptors = 0;
            for (const auto& descriptor : storage_.imports) {
                fallback_lookup_tables += descriptor.original_first_thunk_rva == 0U ? 1U : 0U;
                bound_descriptors += descriptor.bound ? 1U : 0U;
                for (const auto& symbol : descriptor.symbols) {
                    ordinal += symbol.imported_by_ordinal ? 1U : 0U;
                    named += symbol.imported_by_ordinal ? 0U : 1U;
                }
            }
            span.attribute("recode.pe.imports.named_symbol_count", static_cast<std::int64_t>(named));
            span.attribute("recode.pe.imports.ordinal_symbol_count", static_cast<std::int64_t>(ordinal));
            span.attribute("recode.pe.imports.lookup_uses_iat_fallback_count",
                           static_cast<std::int64_t>(fallback_lookup_tables));
            span.attribute("recode.pe.imports.bound_descriptor_count", static_cast<std::int64_t>(bound_descriptors));
            span.attribute("recode.pe.imports.pointer_width_bytes", storage_.optional.pe32_plus ? std::int64_t{8}
                                                                                               : std::int64_t{4});
        } else if (index == DirectoryIndex::import_address_table) {
            span.attribute("recode.pe.iat.slot_count", static_cast<std::int64_t>(storage_.iat_entries.size()));
            span.attribute("recode.pe.iat.pointer_width_bytes", storage_.optional.pe32_plus ? std::int64_t{8}
                                                                                           : std::int64_t{4});
        } else if (index == DirectoryIndex::base_relocation_table) {
            std::map<std::uint16_t, std::int64_t> relocation_types;
            std::uint64_t relocation_bytes = 0;
            for (const auto& block : storage_.relocations) {
                relocation_bytes += block.block_size;
                for (const auto& entry : block.entries) {
                    ++relocation_types[entry.type];
                }
            }
            std::int64_t architecture_specific = 0;
            std::int64_t unknown = 0;
            std::int64_t active_targets = 0;
            const std::size_t maximum_type_fields = 16U;
            std::size_t emitted_types = 0;
            std::int64_t other_type_count = 0;
            for (const auto& [type, count] : relocation_types) {
                active_targets += type == 0U ? 0 : count;
                switch (type) {
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                    case 4:
                    case 10:
                        break;
                    case 5:
                    case 6:
                    case 7:
                    case 8:
                    case 9:
                        architecture_specific += count;
                        break;
                    default:
                        unknown += count;
                        break;
                }
                if (emitted_types++ < maximum_type_fields) {
                    const std::string key = "recode.pe.relocations.type_" + std::to_string(type) + ".count";
                    span.attribute(key, count);
                } else {
                    other_type_count += count;
                }
            }
            span.attribute("recode.pe.relocations.distinct_type_count", static_cast<std::int64_t>(relocation_types.size()));
            span.attribute("recode.pe.relocations.unreported_type_entry_count", other_type_count);
            span.attribute("recode.pe.relocations.absolute_padding_count",
                           relocation_types.contains(0U) ? relocation_types.at(0U) : 0);
            span.attribute("recode.pe.relocations.high_count",
                           relocation_types.contains(1U) ? relocation_types.at(1U) : 0);
            span.attribute("recode.pe.relocations.low_count",
                           relocation_types.contains(2U) ? relocation_types.at(2U) : 0);
            span.attribute("recode.pe.relocations.highlow_count",
                           relocation_types.contains(3U) ? relocation_types.at(3U) : 0);
            span.attribute("recode.pe.relocations.highadj_count",
                           relocation_types.contains(4U) ? relocation_types.at(4U) : 0);
            span.attribute("recode.pe.relocations.dir64_count",
                           relocation_types.contains(10U) ? relocation_types.at(10U) : 0);
            span.attribute("recode.pe.relocations.architecture_specific_count", architecture_specific);
            span.attribute("recode.pe.relocations.unknown_type_count", unknown);
            span.attribute("recode.pe.relocations.block_bytes_consumed", static_cast<std::int64_t>(relocation_bytes));
            span.attribute("recode.pe.relocations.accepted_target_count", active_targets);
            span.attribute("recode.pe.relocations.invalid_target_count", std::int64_t{0});
            span.attribute("recode.pe.relocations.pointer_width_bytes", storage_.optional.pe32_plus ? std::int64_t{8}
                                                                                                  : std::int64_t{4});
        } else if (index == DirectoryIndex::debug) {
            std::size_t code_view_count = 0;
            std::size_t valid_code_view_count = 0;
            std::size_t rsds_count = 0;
            std::size_t nb10_count = 0;
            std::size_t pdb_path_present_count = 0;
            std::size_t file_offset_only_count = 0;
            for (const auto& entry : storage_.debug_entries) {
                code_view_count += entry.type == DebugType::code_view ? 1U : 0U;
                file_offset_only_count += entry.address_of_raw_data == 0U && entry.pointer_to_raw_data != 0U ? 1U : 0U;
                if (!entry.code_view) {
                    continue;
                }
                valid_code_view_count += entry.code_view->valid ? 1U : 0U;
                rsds_count += entry.code_view->signature == "RSDS" ? 1U : 0U;
                nb10_count += entry.code_view->signature == "NB10" ? 1U : 0U;
                pdb_path_present_count += entry.code_view->path.empty() ? 0U : 1U;
            }
            span.attribute("recode.pe.debug.code_view_count", static_cast<std::int64_t>(code_view_count));
            span.attribute("recode.pe.debug.valid_code_view_count", static_cast<std::int64_t>(valid_code_view_count));
            span.attribute("recode.pe.debug.rsds_count", static_cast<std::int64_t>(rsds_count));
            span.attribute("recode.pe.debug.nb10_count", static_cast<std::int64_t>(nb10_count));
            span.attribute("recode.pe.debug.pdb_path_present_count", static_cast<std::int64_t>(pdb_path_present_count));
            span.attribute("recode.pe.debug.file_offset_only_count", static_cast<std::int64_t>(file_offset_only_count));
        } else if (index == DirectoryIndex::exception_table) {
            const auto packed = std::ranges::count_if(storage_.exception_functions,
                                                       [](const RuntimeFunction& item) { return item.packed_unwind_data.has_value(); });
            const auto chained = std::ranges::count_if(storage_.exception_functions,
                                                        [](const RuntimeFunction& item) {
                                                            return item.chained_function.has_value();
                                                        });
            span.attribute("recode.pe.exceptions.machine", machine_name(storage_.coff.machine));
            span.attribute("recode.pe.exceptions.runtime_function_count",
                           static_cast<std::int64_t>(storage_.exception_functions.size()));
            span.attribute("recode.pe.exceptions.packed_unwind_count", static_cast<std::int64_t>(packed));
            span.attribute("recode.pe.exceptions.chained_runtime_function_count",
                           static_cast<std::int64_t>(chained));
            span.attribute("recode.pe.exceptions.chpe_metadata_present",
                           storage_.load_config && storage_.load_config->chpe_metadata_pointer != 0U);
        } else if (index == DirectoryIndex::tls_table) {
            span.attribute("recode.pe.tls.present", storage_.tls.has_value());
            span.attribute("recode.pe.tls.callback_count",
                           static_cast<std::int64_t>(storage_.tls ? storage_.tls->callback_addresses.size() : 0U));
            span.attribute("recode.pe.tls.callback_terminator_observed", tls_callback_terminated_);
            span.attribute("recode.pe.tls.pointer_width_bytes", storage_.optional.pe32_plus ? std::int64_t{8}
                                                                                           : std::int64_t{4});
            if (storage_.tls) {
                std::string samples;
                const auto sample_count = std::min<std::size_t>(4U, storage_.tls->callback_addresses.size());
                for (std::size_t sample = 0; sample < sample_count; ++sample) {
                    if (!samples.empty()) samples.push_back(',');
                    samples += parse_offset_hex(storage_.tls->callback_addresses[sample]);
                }
                span.attribute("recode.pe.tls.callback_address_samples", samples);
                span.attribute("recode.pe.tls.callback_samples_suppressed",
                               static_cast<std::int64_t>(storage_.tls->callback_addresses.size() - sample_count));
            }
        } else if (index == DirectoryIndex::load_config && storage_.load_config) {
            const auto& config = *storage_.load_config;
            span.attribute("recode.pe.load_config.declared_size", static_cast<std::int64_t>(config.size));
            span.attribute("recode.pe.load_config.decoded_size", static_cast<std::int64_t>(config.available_size));
            span.attribute("recode.pe.load_config.major_version", static_cast<std::int64_t>(config.major_version));
            span.attribute("recode.pe.load_config.minor_version", static_cast<std::int64_t>(config.minor_version));
            span.attribute("recode.pe.load_config.guard_cf_instrumented", (config.guard_flags & 0x100U) != 0U);
            span.attribute("recode.pe.load_config.guard_cf_present",
                           config.guard_cf_function_table != 0U || config.guard_cf_check_function_pointer != 0U);
            span.attribute("recode.pe.load_config.guard_cf_table_present", config.guard_cf_function_table != 0U);
            span.attribute("recode.pe.load_config.guard_cf_function_count",
                           static_cast<std::int64_t>(config.guard_cf_function_count));
            span.attribute("recode.pe.load_config.guard_address_taken_iat_present",
                           config.guard_address_taken_iat_entry_table != 0U);
            span.attribute("recode.pe.load_config.guard_address_taken_iat_count",
                           static_cast<std::int64_t>(config.guard_address_taken_iat_entry_count));
            span.attribute("recode.pe.load_config.guard_long_jump_table_present",
                           config.guard_long_jump_target_table != 0U);
            span.attribute("recode.pe.load_config.guard_long_jump_target_count",
                           static_cast<std::int64_t>(config.guard_long_jump_target_count));
            span.attribute("recode.pe.load_config.chpe_metadata_present", config.chpe_metadata_pointer != 0U);
            span.attribute("recode.pe.load_config.arm64ec_metadata_present", config.arm64ec_metadata_pointer != 0U);
        } else if (index == DirectoryIndex::resource_table) {
            span.attribute("recode.pe.resource.leaf_count",
                           static_cast<std::int64_t>(storage_.resources ? storage_.resources->leaves.size() : 0U));
            span.attribute("recode.pe.resource.named_identifier_count",
                           static_cast<std::int64_t>(resource_named_identifier_count_));
            span.attribute("recode.pe.resource.numeric_identifier_count",
                           static_cast<std::int64_t>(resource_numeric_identifier_count_));
            span.attribute("recode.pe.resource.payload_bytes", static_cast<std::int64_t>(resource_payload_bytes_));
            span.attribute("recode.pe.resource.maximum_depth",
                           static_cast<std::int64_t>(resource_maximum_depth_));
        } else if (index == DirectoryIndex::security) {
            std::uint64_t certificate_payload_bytes = 0;
            for (const auto& certificate : storage_.certificates) {
                certificate_payload_bytes += certificate.certificate_bytes.size();
            }
            span.attribute("recode.pe.security.certificate_count", static_cast<std::int64_t>(storage_.certificates.size()));
            span.attribute("recode.pe.security.certificate_payload_bytes",
                           static_cast<std::int64_t>(certificate_payload_bytes));
        } else if (index == DirectoryIndex::bound_import) {
            std::size_t forwarder_count = 0;
            for (const auto& descriptor : storage_.bound_imports) {
                forwarder_count += descriptor.forwarder_modules.size();
            }
            span.attribute("recode.pe.bound_import.forwarder_reference_count",
                           static_cast<std::int64_t>(forwarder_count));
        } else if (index == DirectoryIndex::delay_import) {
            std::size_t symbol_count = 0;
            std::size_t rva_descriptor_count = 0;
            for (const auto& descriptor : storage_.delay_imports) {
                symbol_count += descriptor.symbols.size();
                rva_descriptor_count += descriptor.uses_rva ? 1U : 0U;
            }
            span.attribute("recode.pe.delay_import.symbol_count", static_cast<std::int64_t>(symbol_count));
            span.attribute("recode.pe.delay_import.rva_descriptor_count", static_cast<std::int64_t>(rva_descriptor_count));
            span.attribute("recode.pe.delay_import.va_descriptor_count",
                           static_cast<std::int64_t>(storage_.delay_imports.size() - rva_descriptor_count));
        } else if (index == DirectoryIndex::clr_runtime_header && storage_.clr_header) {
            const auto& clr = *storage_.clr_header;
            const auto image_size = storage_.optional.size_of_image;
            const bool metadata_range_in_image = clr.metadata_rva <= image_size &&
                                                 clr.metadata_size <= image_size - clr.metadata_rva;
            bool metadata_range_mapped = false;
            if (metadata_range_in_image) {
                const Va metadata_start = storage_.optional.image_base + clr.metadata_rva;
                metadata_range_mapped = clr.metadata_size == 0U || std::ranges::any_of(
                    storage_.memory_regions, [&](const MemoryRegion& region) {
                        if (metadata_start < region.start) {
                            return false;
                        }
                        const auto delta = metadata_start - region.start;
                        return delta <= region.size && clr.metadata_size <= region.size - delta;
                    });
            }
            span.attribute("recode.pe.clr.header_size", static_cast<std::int64_t>(clr.size));
            span.attribute("recode.pe.clr.runtime_major", static_cast<std::int64_t>(clr.major_runtime_version));
            span.attribute("recode.pe.clr.runtime_minor", static_cast<std::int64_t>(clr.minor_runtime_version));
            span.attribute("recode.pe.clr.native_entry_point", clr.entry_point_is_native);
            span.attribute("recode.pe.clr.metadata_size", static_cast<std::int64_t>(clr.metadata_size));
            span.attribute("recode.pe.clr.metadata_range_in_image", metadata_range_in_image);
            span.attribute("recode.pe.clr.metadata_range_mapped", metadata_range_mapped);
            span.attribute("recode.pe.clr.strong_name_signature_present", clr.strong_name_signature_size != 0U);
            span.attribute("recode.pe.clr.managed_native_header_present", clr.managed_native_header_size != 0U);
        } else if (index == DirectoryIndex::architecture) {
            span.attribute("recode.pe.architecture_directory.present", storage_.architecture_directory.has_value());
            span.attribute("recode.pe.architecture_directory.file_backed",
                           storage_.architecture_directory && storage_.architecture_directory->file_offset.has_value());
            span.attribute("recode.pe.architecture_directory.payload_bytes",
                           static_cast<std::int64_t>(storage_.architecture_directory
                                                         ? storage_.architecture_directory->size
                                                         : 0U));
        } else if (index == DirectoryIndex::global_pointer) {
            span.attribute("recode.pe.global_pointer.present", storage_.global_pointer_directory.has_value());
            span.attribute("recode.pe.global_pointer.file_backed",
                           storage_.global_pointer_directory && storage_.global_pointer_directory->file_offset.has_value());
        }
    }

    // Related source:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ArchitectureDataDirectory.java
    /// Parses the bounded architecture-specific ASCII directory payload.
    /// @param directory_value Validated directory slot; its address/size are still rechecked before reading payload
    /// bytes.
    /// @return Success when empty or when its bounded payload is decoded.
    /// Failure: Returns a directory error for an out-of-image or malformed payload.
    /// @post Stores the parsed architecture payload while leaving original mapped bytes unchanged.
    [[nodiscard]] std::expected<void, ParseError> parse_architecture(const DataDirectory& directory_value) {
        constexpr std::uint32_t maximum_copyright_size = 1000;
        // Match the upstream loader's small printable architecture payload bound before allocating or scanning it.
        if (directory_value.size > maximum_copyright_size) {
            return parse_failure<void>(ParseErrorCode::limit_exceeded, directory_value.rva,
                                       "Architecture directory exceeds the Ghidra size limit");
        }
        const auto file_offset = raw_offset_for_rva(directory_value.rva);
        if (!file_offset || !valid_range(*file_offset, directory_value.size, reader_.bytes().size())) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "Architecture directory is not file-backed");
        }
        auto bytes = reader_.span(*file_offset, directory_value.size, "architecture directory");
        if (!bytes) {
            return std::unexpected(bytes.error());
        }
        ArchitectureDirectory architecture;
        architecture.rva = directory_value.rva;
        architecture.size = directory_value.size;
        architecture.file_offset = *file_offset;
        const auto nul = std::find(bytes->begin(), bytes->end(), Byte{0});
        architecture.copyright.assign(reinterpret_cast<const char*>(bytes->data()),
                                      static_cast<std::size_t>(std::distance(bytes->begin(), nul)));
        while (!architecture.copyright.empty() && static_cast<unsigned char>(architecture.copyright.back()) <= 0x20U) {
            architecture.copyright.pop_back();
        }
        storage_.architecture_directory = std::move(architecture);
        return {};
    }

    // Related source:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/GlobalPointerDataDirectory.java
    /// Validates and records the global-pointer directory RVA.
    /// @param directory_value Populated global-pointer slot from the optional header.
    /// @return Success when the RVA and preferred VA can be represented and stored.
    /// Failure: Returns a categorized directory error when the address lies outside the image or VA addition overflows.
    /// @post Stores the normalized directory metadata without dereferencing the global pointer.
    [[nodiscard]] std::expected<void, ParseError> parse_global_pointer(const DataDirectory& directory_value) {
        // The optional-header validation already proved ImageBase + SizeOfImage is representable, so adding an
        // in-range directory RVA remains safe; rva_for_va then rejects a value beyond the image's declared extent.
        auto global_pointer_va = rva_for_va(storage_.optional.image_base + directory_value.rva);
        if (!global_pointer_va) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "Global-pointer directory RVA is outside the image");
        }
        GlobalPointerDirectory global_pointer;
        global_pointer.rva = directory_value.rva;
        global_pointer.size = directory_value.size;
        global_pointer.global_pointer_va = storage_.optional.image_base + directory_value.rva;
        global_pointer.file_offset = raw_offset_for_rva(directory_value.rva);
        storage_.global_pointer_directory = std::move(global_pointer);
        return {};
    }

    // Related source:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ExportDataDirectory.java
    /// Parses the export directory and its name/function tables.
    /// @param directory_value Populated export slot whose fixed header and tables are read from mapped RVAs.
    /// @return Success when every declared function/name entry and any forwarder string is structurally valid.
    /// Failure: Returns an export/directory error for missing mapped bytes, excessive counts, bad ordinals, or invalid
    /// targets.
    /// @post Stores the directory header and expanded ordinal-ordered symbols only as parsing succeeds.
    [[nodiscard]] std::expected<void, ParseError> parse_exports(const DataDirectory& directory_value) {
        if (directory_value.size < 40) {
            return parse_failure<void>(ParseErrorCode::invalid_export, directory_value.rva,
                                       "Export directory is shorter than IMAGE_EXPORT_DIRECTORY");
        }
        auto characteristics = mapped_u32(directory_value.rva);
        auto timestamp = mapped_u32(directory_value.rva + 4);
        auto major = mapped_u16(directory_value.rva + 8);
        auto minor = mapped_u16(directory_value.rva + 10);
        auto name_rva = mapped_u32(directory_value.rva + 12);
        auto ordinal_base = mapped_u32(directory_value.rva + 16);
        auto function_count = mapped_u32(directory_value.rva + 20);
        auto name_count = mapped_u32(directory_value.rva + 24);
        auto functions_rva = mapped_u32(directory_value.rva + 28);
        auto names_rva = mapped_u32(directory_value.rva + 32);
        auto ordinals_rva = mapped_u32(directory_value.rva + 36);
        if (!characteristics || !timestamp || !major || !minor || !name_rva || !ordinal_base || !function_count ||
            !name_count || !functions_rva || !names_rva || !ordinals_rva) {
            return parse_failure<void>(ParseErrorCode::invalid_export, directory_value.rva,
                                       "Export directory contains an unmapped field");
        }
        if (*function_count > options_.maximum_directory_entries || *name_count > options_.maximum_directory_entries) {
            return parse_failure<void>(ParseErrorCode::limit_exceeded, directory_value.rva,
                                       "Export tables exceed the configured entry limit");
        }
        if (*function_count > std::numeric_limits<std::uint32_t>::max() - *ordinal_base) {
            return parse_failure<void>(ParseErrorCode::invalid_export, directory_value.rva + 16,
                                       "Export ordinal range overflows");
        }
        ExportDirectory exports;
        exports.characteristics = *characteristics;
        exports.time_date_stamp = *timestamp;
        exports.major_version = *major;
        exports.minor_version = *minor;
        exports.name_rva = *name_rva;
        exports.ordinal_base = *ordinal_base;
        exports.number_of_functions = *function_count;
        exports.number_of_names = *name_count;
        exports.address_of_functions_rva = *functions_rva;
        exports.address_of_names_rva = *names_rva;
        exports.address_of_name_ordinals_rva = *ordinals_rva;
        auto export_name = mapped_string(*name_rva, 1U << 16, "export DLL name");
        if (!export_name) {
            return std::unexpected(export_name.error());
        }
        exports.name = *export_name;
        exports.address_of_functions_file_offset = raw_offset_for_rva(*functions_rva);
        exports.address_of_names_file_offset = raw_offset_for_rva(*names_rva);
        exports.address_of_name_ordinals_file_offset = raw_offset_for_rva(*ordinals_rva);
        std::vector<std::optional<std::string>> names(*name_count);
        std::vector<std::uint16_t> name_ordinals(*name_count);
        // The name-ordinal table maps each named entry to an EAT index; storing by that index later also preserves
        // unnamed exports instead of treating the name table as the complete export list.
        for (std::uint32_t index = 0; index < *name_count; ++index) {
            const auto name_delta = static_cast<std::uint64_t>(index) * 4U;
            if (name_delta > std::numeric_limits<Rva>::max() ||
                *names_rva > std::numeric_limits<Rva>::max() - name_delta) {
                return parse_failure<void>(ParseErrorCode::invalid_export, *names_rva, "Export name table overflows");
            }
            const auto name_slot = *names_rva + static_cast<Rva>(name_delta);
            auto name_pointer = mapped_u32(name_slot);
            if (!name_pointer) {
                return parse_failure<void>(ParseErrorCode::invalid_export, *names_rva, "Export name table is unmapped");
            }
            auto name = mapped_string(*name_pointer, 1U << 16, "export name");
            const auto ordinal_delta = static_cast<std::uint64_t>(index) * 2U;
            if (ordinal_delta > std::numeric_limits<Rva>::max() ||
                *ordinals_rva > std::numeric_limits<Rva>::max() - ordinal_delta) {
                return parse_failure<void>(ParseErrorCode::invalid_export, *ordinals_rva,
                                           "Export ordinal table overflows");
            }
            auto ordinal = mapped_u16(*ordinals_rva + static_cast<Rva>(ordinal_delta));
            if (!name || !ordinal) {
                return parse_failure<void>(ParseErrorCode::invalid_export, *names_rva,
                                           "Export name or ordinal table is malformed");
            }
            if (*ordinal >= *function_count) {
                return parse_failure<void>(ParseErrorCode::invalid_export,
                                           *ordinals_rva + static_cast<Rva>(ordinal_delta),
                                           "Export name ordinal exceeds function table");
            }
            names[*ordinal] = std::move(*name);
            name_ordinals[index] = *ordinal;
        }
        storage_.exported_symbols.reserve(*function_count);
        for (std::uint32_t index = 0; index < *function_count; ++index) {
            const auto function_delta = static_cast<std::uint64_t>(index) * 4U;
            if (function_delta > std::numeric_limits<Rva>::max() ||
                *functions_rva > std::numeric_limits<Rva>::max() - function_delta) {
                return parse_failure<void>(ParseErrorCode::invalid_export, *functions_rva,
                                           "Export function table overflows");
            }
            const auto function_slot = *functions_rva + static_cast<Rva>(function_delta);
            auto function_rva = mapped_u32(function_slot);
            if (!function_rva) {
                return parse_failure<void>(ParseErrorCode::invalid_export, *functions_rva,
                                           "Export function table is unmapped");
            }
            ExportedSymbol symbol;
            symbol.ordinal = *ordinal_base + index;
            symbol.name = names[index];
            symbol.address_rva = *function_rva;
            symbol.address_va = storage_.optional.image_base + *function_rva;
            symbol.file_offset = raw_offset_for_rva(*function_rva);
            const auto function_rva_u64 = static_cast<std::uint64_t>(*function_rva);
            const auto export_end_rva = static_cast<std::uint64_t>(directory_value.rva) + directory_value.size;
            // PE forwarders are encoded as strings inside the export directory's own RVA range; the same integer
            // outside that range is a normal code/data RVA and must satisfy SizeOfImage instead.
            const bool forwarded = function_rva_u64 >= directory_value.rva && function_rva_u64 < export_end_rva;
            if (!forwarded && *function_rva != 0 && *function_rva >= storage_.optional.size_of_image) {
                return parse_failure<void>(ParseErrorCode::invalid_export, function_slot,
                                           "Export function RVA is outside SizeOfImage");
            }
            symbol.forwarded = forwarded;
            if (forwarded) {
                const auto remaining = export_end_rva - function_rva_u64;
                auto forwarder = mapped_string(*function_rva, remaining, "export forwarder");
                if (!forwarder) {
                    return parse_failure<void>(ParseErrorCode::invalid_export, *function_rva,
                                               "Export forwarder is not terminated within the export directory");
                }
                symbol.forwarder = std::move(*forwarder);
                symbol.file_offset = raw_offset_for_rva(*function_rva);
            }
            storage_.exported_symbols.push_back(std::move(symbol));
        }
        storage_.exports = std::move(exports);
        return {};
    }

    // Related sources:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImportDataDirectory.java,
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImportDescriptor.java,
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ThunkData.java,
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImportByName.java
    /// Parses import descriptors, import-by-name records, and thunk slots.
    /// @param directory_value Populated import slot bounding the descriptor sequence.
    /// @return Success at the all-zero terminator after each descriptor and its thunks are decoded.
    /// Failure: Returns an import/directory error for unterminated tables, invalid RVAs, or malformed names/thunks.
    /// @post Appends descriptors in file order; each descriptor preserves the INT/IAT slot relationship.
    [[nodiscard]] std::expected<void, ParseError> parse_imports(const DataDirectory& directory_value) {
        constexpr std::uint32_t descriptor_size = 20;
        if (directory_value.rva > std::numeric_limits<Rva>::max() - directory_value.size) {
            return parse_failure<void>(ParseErrorCode::invalid_import, directory_value.rva,
                                       "Import descriptor directory overflows the RVA space");
        }
        bool terminated = false;
        // The import table is a sentinel-terminated sequence, but the directory size remains the hard scan bound.
        for (std::uint32_t offset = 0; directory_value.size - offset >= descriptor_size; offset += descriptor_size) {
            const auto rva = directory_value.rva + offset;
            auto original = mapped_u32(rva);
            auto timestamp = mapped_u32(rva + 4);
            auto forwarder = mapped_u32(rva + 8);
            auto name_rva = mapped_u32(rva + 12);
            auto first_thunk = mapped_u32(rva + 16);
            if (!original || !timestamp || !forwarder || !name_rva || !first_thunk) {
                return parse_failure<void>(ParseErrorCode::invalid_import, rva, "Import descriptor is unmapped");
            }
            if (*original == 0 && *timestamp == 0 && *forwarder == 0 && *name_rva == 0 && *first_thunk == 0) {
                terminated = true;
                break;
            }
            if (*name_rva == 0 || *first_thunk == 0) {
                return parse_failure<void>(ParseErrorCode::invalid_import, rva,
                                           "Import descriptor lacks a DLL name or IAT");
            }
            auto dll_name = mapped_string(*name_rva, 1U << 16, "import DLL name");
            if (!dll_name) {
                return std::unexpected(dll_name.error());
            }
            ImportDescriptor descriptor;
            descriptor.dll_name = std::move(*dll_name);
            descriptor.name_rva = *name_rva;
            descriptor.name_file_offset = raw_offset_for_rva(*name_rva);
            descriptor.original_first_thunk_rva = *original;
            descriptor.first_thunk_rva = *first_thunk;
            descriptor.time_date_stamp = *timestamp;
            descriptor.forwarder_chain = *forwarder;
            descriptor.bound = *timestamp != 0;
            // Bound images can omit OriginalFirstThunk after the loader has overwritten IAT values, so preserve the
            // PE fallback to FirstThunk for the lookup source when no independent INT is provided.
            const auto int_rva = *original != 0 ? *original : *first_thunk;
            auto thunks = parse_thunks(descriptor.symbols, int_rva, *first_thunk, options_.maximum_directory_entries);
            if (!thunks) {
                return std::unexpected(thunks.error());
            }
            storage_.imports.push_back(std::move(descriptor));
        }
        if (!terminated) {
            return parse_failure<void>(ParseErrorCode::invalid_import, directory_value.rva + directory_value.size,
                                       "Import descriptor array has no null terminator");
        }
        return {};
    }

    /// Parses one INT/IAT pair and appends decoded imported symbols.
    /// @param symbols Destination sequence; successfully decoded thunks are appended in table order.
    /// @param int_rva RVA of the lookup table, which may fall back to the IAT for bound images.
    /// @param iat_rva RVA of the corresponding destination table receiving resolved addresses.
    /// @param maximum_entries Hard upper bound that prevents missing terminators from causing unbounded traversal.
    /// @param thunk_values_are_va True for legacy delay-import descriptors whose source thunk values encode VAs.
    /// @return Success after a null thunk terminator, including an empty table.
    /// Failure: Returns an import error for overflow, missing mapped slots, invalid name/ordinal encoding, or no
    /// terminator.
    /// @post Appends only complete symbols; callers discard the enclosing descriptor if a later thunk fails.
    [[nodiscard]] std::expected<void, ParseError> parse_thunks(std::vector<ImportedSymbol>& symbols, Rva int_rva,
                                                               Rva iat_rva, std::uint32_t maximum_entries,
                                                               bool thunk_values_are_va = false) {
        const std::uint64_t width = storage_.optional.pe32_plus ? 8 : 4;
        // The ordinal flag occupies the top bit of the pointer-sized thunk; choosing width first avoids treating a
        // PE32 value as an ordinal based on the unrelated high half of a 64-bit temporary.
        const std::uint64_t ordinal_flag = storage_.optional.pe32_plus ? 0x8000000000000000ULL : 0x80000000ULL;
        const std::uint64_t value_mask = storage_.optional.pe32_plus ? 0x7fffffffffffffffULL : 0x7fffffffULL;
        for (std::uint32_t index = 0; index < maximum_entries; ++index) {
            const auto int_delta = static_cast<std::uint64_t>(index) * width;
            if (int_delta > std::numeric_limits<Rva>::max() || int_rva > std::numeric_limits<Rva>::max() - int_delta ||
                iat_rva > std::numeric_limits<Rva>::max() - int_delta) {
                return parse_failure<void>(ParseErrorCode::invalid_import, int_rva,
                                           "Import thunk table overflows the RVA space");
            }
            const auto int_slot = int_rva + static_cast<Rva>(int_delta);
            const auto iat_slot = iat_rva + static_cast<Rva>(int_delta);
            const auto iat_value = storage_.optional.pe32_plus
                                       ? mapped_u64(iat_slot)
                                       : mapped_u32(iat_slot).transform(
                                             [](std::uint32_t value) { return static_cast<std::uint64_t>(value); });
            if (!iat_value) {
                return parse_failure<void>(ParseErrorCode::invalid_import, iat_slot,
                                           "Import address table slot is unmapped");
            }
            std::optional<std::uint64_t> thunk;
            if (storage_.optional.pe32_plus) {
                thunk = mapped_u64(int_slot);
            } else if (auto value = mapped_u32(int_slot)) {
                thunk = static_cast<std::uint64_t>(*value);
            }
            if (!thunk) {
                return parse_failure<void>(ParseErrorCode::invalid_import, int_slot,
                                           "Import thunk table is unmapped or unterminated");
            }
            if (*thunk == 0) {
                return {};
            }
            ImportedSymbol symbol;
            symbol.int_slot_rva = int_slot;
            symbol.iat_slot_rva = iat_slot;
            symbol.iat_slot_va = storage_.optional.image_base + iat_slot;
            symbol.iat_slot_file_offset = raw_offset_for_rva(iat_slot);
            symbol.thunk_value = *thunk;
            symbol.imported_by_ordinal = (*thunk & ordinal_flag) != 0;
            if (symbol.imported_by_ordinal) {
                symbol.ordinal = static_cast<std::uint16_t>(*thunk & 0xffffU);
            } else {
                const auto address_of_data = *thunk & value_mask;
                std::optional<Rva> name_rva;
                if (thunk_values_are_va) {
                    // Legacy delay-import fields may contain preferred VAs; normalize them before mapped reads so
                    // the rest of the thunk decoder operates exclusively in RVA space.
                    name_rva = rva_for_va(address_of_data);
                } else if (address_of_data <= std::numeric_limits<Rva>::max()) {
                    name_rva = static_cast<Rva>(address_of_data);
                }
                if (!name_rva) {
                    return parse_failure<void>(ParseErrorCode::invalid_import, int_slot,
                                               "Import-by-name pointer is not a valid image RVA");
                }
                if (*name_rva > std::numeric_limits<Rva>::max() - 2U) {
                    return parse_failure<void>(ParseErrorCode::invalid_import, *name_rva,
                                               "Import-by-name RVA overflows");
                }
                auto hint = mapped_u16(*name_rva);
                auto name = mapped_string(*name_rva + 2, 1U << 16, "import name");
                if (!hint || !name) {
                    return parse_failure<void>(ParseErrorCode::invalid_import, *name_rva,
                                               "Import-by-name record is malformed");
                }
                symbol.hint = *hint;
                symbol.name = std::move(*name);
                symbol.import_by_name_rva = *name_rva;
                symbol.import_by_name_file_offset = raw_offset_for_rva(*name_rva);
            }
            symbols.push_back(std::move(symbol));
        }
        return parse_failure<void>(ParseErrorCode::limit_exceeded, int_rva,
                                   "Import thunk table has no terminator before the configured limit");
    }

    /// Parses the raw import-address-table directory slots.
    /// @param directory_value Populated IAT slot; its declared size determines the number of pointer-width entries.
    /// @return Success after every complete slot in the bounded directory is read.
    /// Failure: Returns a directory error for a partial-width tail or an unmapped slot.
    /// @post Appends raw IAT values without interpreting them as imported symbols.
    [[nodiscard]] std::expected<void, ParseError> parse_iat(const DataDirectory& directory_value) {
        // IAT entries are pointer-width values; rejecting a partial final slot avoids exposing a truncated pointer.
        const std::uint32_t slot_size = storage_.optional.pe32_plus ? 8 : 4;
        if (directory_value.size % slot_size != 0) {
            return parse_failure<void>(ParseErrorCode::invalid_import, directory_value.rva,
                                       "Import address table size is not pointer aligned");
        }
        const auto slot_count = directory_value.size / slot_size;
        if (slot_count > options_.maximum_directory_entries) {
            return parse_failure<void>(ParseErrorCode::limit_exceeded, directory_value.rva,
                                       "Import address table exceeds the configured entry limit");
        }
        storage_.iat_entries.reserve(slot_count);
        for (std::uint32_t index = 0; index < slot_count; ++index) {
            const auto delta = static_cast<std::uint64_t>(index) * slot_size;
            if (delta > std::numeric_limits<Rva>::max() ||
                directory_value.rva > std::numeric_limits<Rva>::max() - delta) {
                return parse_failure<void>(ParseErrorCode::invalid_import, directory_value.rva,
                                           "Import address table slot overflows the RVA space");
            }
            const auto slot_rva = directory_value.rva + static_cast<Rva>(delta);
            const auto value = storage_.optional.pe32_plus ? mapped_u64(slot_rva)
                                                           : mapped_u32(slot_rva).transform([](std::uint32_t item) {
                                                                 return static_cast<std::uint64_t>(item);
                                                             });
            if (!value) {
                return parse_failure<void>(ParseErrorCode::invalid_import, slot_rva,
                                           "Import address table slot is unmapped");
            }
            storage_.iat_entries.push_back(
                IatEntry{slot_rva, storage_.optional.image_base + slot_rva, raw_offset_for_rva(slot_rva), *value});
        }
        return {};
    }

    // Related source:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/BaseRelocationDataDirectory.java
    /// Parses base-relocation blocks and validates every target RVA.
    /// @param directory_value Populated relocation slot bounded by its declared RVA and size.
    /// @return Success after all complete blocks and their entries have been decoded.
    /// Failure: Returns a relocation error for malformed block sizes, unmapped words, or targets outside SizeOfImage.
    /// @post Describes fixups but deliberately does not apply them to the preferred-base mapped bytes.
    [[nodiscard]] std::expected<void, ParseError> parse_relocations(const DataDirectory& directory_value) {
        std::uint32_t offset = 0;
        while (offset < directory_value.size) {
            if (directory_value.size - offset < 8) {
                return parse_failure<void>(ParseErrorCode::invalid_relocation, directory_value.rva + offset,
                                           "Relocation block header is truncated");
            }
            const auto block_rva = directory_value.rva + offset;
            auto page = mapped_u32(block_rva);
            auto block_size = mapped_u32(block_rva + 4);
            if (!page || !block_size) {
                return parse_failure<void>(ParseErrorCode::invalid_relocation, block_rva,
                                           "Relocation block is unmapped");
            }
            if (*page == 0 && *block_size == 0) {
                // Accept the all-zero block terminator without treating its remaining directory bytes as entries.
                break;
            }
            if (*block_size < 8 || (*block_size & 1U) != 0 || *block_size > directory_value.size - offset) {
                return parse_failure<void>(ParseErrorCode::invalid_relocation, block_rva + 4,
                                           "Relocation block size is invalid");
            }
            RelocationBlock block;
            block.page_rva = *page;
            block.block_size = *block_size;
            block.file_offset = raw_offset_for_rva(block_rva);
            const auto entry_count = (*block_size - 8) / 2;
            for (std::uint32_t index = 0; index < entry_count; ++index) {
                const auto entry_delta = static_cast<std::uint64_t>(index) * 2U;
                if (entry_delta > std::numeric_limits<Rva>::max() - 8U ||
                    block_rva > std::numeric_limits<Rva>::max() - 8U - entry_delta) {
                    return parse_failure<void>(ParseErrorCode::invalid_relocation, block_rva,
                                               "Relocation entry address overflows");
                }
                const auto entry_rva = block_rva + 8U + static_cast<Rva>(entry_delta);
                auto raw_value = mapped_u16(entry_rva);
                if (!raw_value) {
                    return parse_failure<void>(ParseErrorCode::invalid_relocation, entry_rva,
                                               "Relocation entry is unmapped");
                }
                RelocationEntry entry;
                entry.raw_value = *raw_value;
                entry.type = static_cast<std::uint16_t>(*raw_value >> 12U);
                entry.offset = static_cast<std::uint16_t>(*raw_value & 0x0fffU);
                if (*page > std::numeric_limits<Rva>::max() - entry.offset) {
                    return parse_failure<void>(ParseErrorCode::invalid_relocation, block_rva,
                                               "Relocation target overflows the RVA space");
                }
                entry.target_rva = *page + entry.offset;
                if (entry.target_rva >= storage_.optional.size_of_image) {
                    return parse_failure<void>(ParseErrorCode::invalid_relocation, entry.target_rva,
                                               "Relocation target is outside SizeOfImage");
                }
                entry.target_va = storage_.optional.image_base + entry.target_rva;
                entry.target_file_offset = raw_offset_for_rva(entry.target_rva);
                block.entries.push_back(entry);
            }
            storage_.relocations.push_back(std::move(block));
            offset += *block_size;
        }
        return {};
    }

    // Related sources:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/DebugDataDirectory.java,
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/debug/DebugDirectoryParser.java,
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/pdb/PdbInfoCodeView.java
    /// Parses debug directory entries and CodeView payloads.
    /// @param directory_value Populated debug slot containing fixed-size IMAGE_DEBUG_DIRECTORY records.
    /// @return Success after every declared record is validated and recognized CodeView payloads are decoded.
    /// Failure: Returns a debug/directory error for truncated records or payloads that claim invalid bounds.
    /// @post Retains raw type/location metadata even for debug kinds this module does not decode.
    [[nodiscard]] std::expected<void, ParseError> parse_debug(const DataDirectory& directory_value) {
        constexpr std::uint32_t entry_size = 28;
        if (directory_value.size % entry_size != 0) {
            return parse_failure<void>(ParseErrorCode::invalid_debug_data, directory_value.rva,
                                       "Debug directory size is not a multiple of IMAGE_DEBUG_DIRECTORY");
        }
        for (std::uint32_t offset = 0; offset < directory_value.size; offset += entry_size) {
            const auto rva = directory_value.rva + offset;
            auto characteristics = mapped_u32(rva);
            auto timestamp = mapped_u32(rva + 4);
            auto major = mapped_u16(rva + 8);
            auto minor = mapped_u16(rva + 10);
            auto type = mapped_u32(rva + 12);
            auto size = mapped_u32(rva + 16);
            auto data_rva = mapped_u32(rva + 20);
            auto raw_pointer = mapped_u32(rva + 24);
            if (!characteristics || !timestamp || !major || !minor || !type || !size || !data_rva || !raw_pointer) {
                return parse_failure<void>(ParseErrorCode::invalid_debug_data, rva,
                                           "Debug directory entry is unmapped");
            }
            DebugDirectoryEntry entry;
            entry.characteristics = *characteristics;
            entry.time_date_stamp = *timestamp;
            entry.major_version = *major;
            entry.minor_version = *minor;
            entry.type_raw = *type;
            entry.type = *type <= 11 ? static_cast<DebugType>(*type) : DebugType::unknown;
            entry.size_of_data = *size;
            entry.address_of_raw_data = *data_rva;
            entry.pointer_to_raw_data = *raw_pointer;
            if (*size != 0) {
                // Prefer the explicit file pointer when valid; otherwise accept the RVA copy used by producers that
                // place debug data in a section but leave PointerToRawData unusable.
                if (valid_range(*raw_pointer, *size, reader_.bytes().size())) {
                    entry.data_file_offset = *raw_pointer;
                } else if (raw_offset_for_rva(*data_rva).has_value() &&
                           valid_range(*raw_offset_for_rva(*data_rva), *size, reader_.bytes().size())) {
                    entry.data_file_offset = *raw_offset_for_rva(*data_rva);
                } else {
                    return parse_failure<void>(ParseErrorCode::invalid_debug_data, rva,
                                               "Debug payload is outside the file");
                }
                if (entry.type == DebugType::code_view) {
                    const auto payload_offset = *entry.data_file_offset;
                    auto signature =
                        reader_.span(payload_offset, std::min<std::uint32_t>(*size, 4), "CodeView signature");
                    if (!signature || signature->size() < 4) {
                        return parse_failure<void>(ParseErrorCode::invalid_debug_data, payload_offset,
                                                   "CodeView payload is truncated");
                    }
                    CodeViewInfo code_view;
                    code_view.signature.assign(reinterpret_cast<const char*>(signature->data()), 4);
                    if (code_view.signature == "RSDS" && *size >= 24) {
                        // RSDS stores a 16-byte GUID, age, and path after the four-byte signature.
                        auto payload = reader_.span(payload_offset, *size, "RSDS payload");
                        auto age = reader_.u32(payload_offset + 20, "RSDS age");
                        if (!payload || !age) {
                            return std::unexpected(!payload ? payload.error() : age.error());
                        }
                        code_view.identifier.assign(payload->begin() + 4, payload->begin() + 20);
                        code_view.age = *age;
                        auto path = read_file_string(reader_, payload_offset + 24, *size - 24, "PDB path");
                        if (path) {
                            code_view.path = std::move(*path);
                            code_view.valid = true;
                        }
                    } else if (code_view.signature == "NB10" && *size >= 16) {
                        // NB10 predates RSDS and identifies the PDB with timestamp plus age instead of a GUID.
                        auto timestamp_value = reader_.u32(payload_offset + 8, "NB10 timestamp");
                        auto age = reader_.u32(payload_offset + 12, "NB10 age");
                        if (!timestamp_value || !age) {
                            return std::unexpected(!timestamp_value ? timestamp_value.error() : age.error());
                        }
                        code_view.identifier.resize(8);
                        std::memcpy(code_view.identifier.data(), &*timestamp_value, 4);
                        std::memcpy(code_view.identifier.data() + 4, &*age, 4);
                        code_view.age = *age;
                        auto path = read_file_string(reader_, payload_offset + 16, *size - 16, "PDB path");
                        if (path) {
                            code_view.path = std::move(*path);
                            code_view.valid = true;
                        }
                    }
                    entry.code_view = std::move(code_view);
                }
            }
            storage_.debug_entries.push_back(std::move(entry));
        }
        return {};
    }

    // Related sources:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ExceptionDataDirectory.java
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageRuntimeFunctionEntries_X86.java
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/PEx64UnwindInfo.java
    /// Parses exception runtime-function records using the target machine width.
    /// @param directory_value Populated exception slot containing architecture-specific table rows.
    /// @return Success after complete rows and their target/unwind addresses have been validated.
    /// Failure: Returns a directory error for partial rows or function/unwind RVAs outside the declared image.
    /// @post Stores metadata only; AMD64 chain references are decoded, but unwind opcodes and code bytes are not.
    [[nodiscard]] std::expected<void, ParseError> parse_exceptions(const DataDirectory& directory_value) {
        // CHPE metadata can require packed ARM-style rows in hybrid images even when the COFF machine value alone
        // does not describe the format of every code range.
        const bool chpe_image = storage_.load_config.has_value() && storage_.load_config->chpe_metadata_pointer != 0;
        const bool packed_arm_records =
            storage_.coff.machine == Machine::arm || storage_.coff.machine == Machine::armnt ||
            storage_.coff.machine == Machine::thumb || storage_.coff.machine == Machine::arm64 ||
            storage_.coff.machine == Machine::arm64ec || storage_.coff.machine == Machine::arm64x || chpe_image;
        const std::uint32_t record_size = packed_arm_records ? 8 : 12;
        if (directory_value.size % record_size != 0) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "Exception directory is not aligned to runtime-function records");
        }
        const auto count = directory_value.size / record_size;
        if (count > options_.maximum_directory_entries) {
            return parse_failure<void>(ParseErrorCode::limit_exceeded, directory_value.rva,
                                       "Exception directory exceeds the configured entry limit");
        }
        storage_.exception_functions.reserve(count);
        for (std::uint32_t index = 0; index < count; ++index) {
            const auto delta = static_cast<std::uint64_t>(index) * record_size;
            if (delta > std::numeric_limits<Rva>::max() ||
                directory_value.rva > std::numeric_limits<Rva>::max() - delta) {
                return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                           "Exception record RVA overflows");
            }
            const auto rva = directory_value.rva + static_cast<Rva>(delta);
            auto begin = mapped_u32(rva);
            if (!begin) {
                return parse_failure<void>(ParseErrorCode::invalid_directory, rva,
                                           "Exception runtime-function begin address is unmapped");
            }
            if (packed_arm_records) {
                // ARM runtime-function records reserve the low begin-address bit; remove it before range/VA use.
                *begin &= ~1U;
            }
            auto end = packed_arm_records ? std::optional<std::uint32_t>(*begin) : mapped_u32(rva + 4);
            auto unwind = packed_arm_records ? mapped_u32(rva + 4) : mapped_u32(rva + 8);
            if (!end || !unwind || (!packed_arm_records && *begin > *end) || *end > storage_.optional.size_of_image) {
                return parse_failure<void>(ParseErrorCode::invalid_directory, rva,
                                           "Exception runtime-function range is invalid");
            }
            RuntimeFunction function;
            function.begin_rva = *begin;
            function.end_rva = *end;
            function.begin_va = storage_.optional.image_base + *begin;
            function.end_va = storage_.optional.image_base + *end;
            if (packed_arm_records && (*unwind & 3U) != 0) {
                // A nonzero low-bit tag means the unwind operations are packed into this word, not addressed by RVA.
                function.packed_unwind_data = *unwind;
                function.unwind_info_rva = 0;
                function.unwind_info_va = 0;
                function.unwind_info_file_offset.reset();
            } else if (packed_arm_records) {
                // A zero low-bit tag denotes an aligned external unwind-info RVA in ARM-style rows.
                function.unwind_info_rva = *unwind & ~3U;
                if (function.unwind_info_rva >= storage_.optional.size_of_image) {
                    return parse_failure<void>(ParseErrorCode::invalid_directory, rva + 4,
                                               "Packed unwind RVA is outside SizeOfImage");
                }
                function.unwind_info_va = storage_.optional.image_base + function.unwind_info_rva;
                function.unwind_info_file_offset = raw_offset_for_rva(function.unwind_info_rva);
            } else {
                if (*unwind >= storage_.optional.size_of_image) {
                    return parse_failure<void>(ParseErrorCode::invalid_directory, rva + 8,
                                               "Unwind RVA is outside SizeOfImage");
                }
                function.unwind_info_rva = *unwind;
                function.unwind_info_va = storage_.optional.image_base + *unwind;
                function.unwind_info_file_offset = raw_offset_for_rva(*unwind);

                // Ghidra marks chained AMD64 runtime rows as body fragments rather than independent functions.
                // Decode only the fixed chain header needed to preserve that ownership relationship; malformed or
                // unsupported unwind payloads remain ordinary rows so optional metadata cannot reject a valid PE.
                if (storage_.coff.machine == Machine::amd64) {
                    const auto version_flags = mapped_byte(function.unwind_info_rva);
                    const auto count_rva = static_cast<std::uint64_t>(function.unwind_info_rva) + 2U;
                    const auto unwind_code_count = count_rva <= std::numeric_limits<Rva>::max()
                                                       ? mapped_byte(static_cast<Rva>(count_rva))
                                                       : std::nullopt;
                    if (version_flags && unwind_code_count) {
                        const auto flags = static_cast<Byte>(*version_flags >> 3U);
                        // Handler and chain flags are mutually exclusive; handler payloads must not be read as parent rows.
                        if ((flags & 0x04U) != 0U && (flags & 0x03U) == 0U) {
                            const auto aligned_code_count =
                                (static_cast<std::uint64_t>(*unwind_code_count) + 1U) & ~std::uint64_t{1U};
                            const auto chain_rva = static_cast<std::uint64_t>(function.unwind_info_rva) + 4U +
                                                   aligned_code_count * 2U;
                            // A row is useful only when the complete aligned parent tuple is mapped and in-image.
                            if (chain_rva <= std::numeric_limits<Rva>::max() - 8U) {
                                const auto chain_begin = mapped_u32(static_cast<Rva>(chain_rva));
                                const auto chain_end = mapped_u32(static_cast<Rva>(chain_rva + 4U));
                                const auto chain_unwind = mapped_u32(static_cast<Rva>(chain_rva + 8U));
                                if (chain_begin && chain_end && chain_unwind && *chain_begin < *chain_end &&
                                    *chain_end <= storage_.optional.size_of_image &&
                                    *chain_unwind < storage_.optional.size_of_image) {
                                    function.chained_function =
                                        ChainedRuntimeFunction{*chain_begin, *chain_end, *chain_unwind};
                                }
                            }
                        }
                    }
                }
            }
            storage_.exception_functions.push_back(function);
        }
        return {};
    }

    // Related sources: ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/TLSDataDirectory.java
    // and ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/TLSDirectory.java
    /// Parses the architecture-dependent TLS directory and callback array.
    /// @param directory_value Populated TLS slot; directory width is selected from PE32 versus PE32+ format.
    /// @return Success after fixed fields and any null-terminated callback list have been decoded.
    /// Failure: Returns a directory error for invalid directory size, address translation, callback slots, or
    /// termination.
    /// @post Stores callback VAs in order without running them or resolving their code.
    [[nodiscard]] std::expected<void, ParseError> parse_tls(const DataDirectory& directory_value) {
        tls_callback_terminated_ = false;
        const std::uint32_t minimum_size = storage_.optional.pe32_plus ? 40 : 24;
        if (directory_value.size < minimum_size) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "TLS directory is shorter than its architecture-specific header");
        }
        if (directory_value.rva > std::numeric_limits<Rva>::max() - directory_value.size) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "TLS directory overflows the RVA space");
        }
        auto read_pointer = [&](Rva rva) -> std::optional<Va> {
            // TLS pointer fields are VAs in both file formats; PE32 values are widened only after reading their
            // actual 32-bit width so sign extension cannot corrupt addresses above 0x7fffffff.
            return storage_.optional.pe32_plus
                       ? mapped_u64(rva)
                       : mapped_u32(rva).transform([](std::uint32_t value) { return static_cast<Va>(value); });
        };
        auto start = read_pointer(directory_value.rva);
        auto end = read_pointer(directory_value.rva + (storage_.optional.pe32_plus ? 8 : 4));
        auto index = read_pointer(directory_value.rva + (storage_.optional.pe32_plus ? 16 : 8));
        auto callbacks = read_pointer(directory_value.rva + (storage_.optional.pe32_plus ? 24 : 12));
        auto zero_fill = mapped_u32(directory_value.rva + (storage_.optional.pe32_plus ? 32 : 16));
        auto characteristics = mapped_u32(directory_value.rva + (storage_.optional.pe32_plus ? 36 : 20));
        if (!start || !end || !index || !callbacks || !zero_fill || !characteristics) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "TLS directory field is unmapped");
        }
        TlsDirectory tls;
        tls.start_address_of_raw_data = *start;
        tls.end_address_of_raw_data = *end;
        tls.address_of_index = *index;
        tls.address_of_callbacks = *callbacks;
        tls.size_of_zero_fill = *zero_fill;
        tls.characteristics = *characteristics;
        if (*callbacks != 0) {
            auto callback_rva = rva_for_va(*callbacks);
            if (!callback_rva) {
                return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                           "TLS callback array address is outside the image");
            }
            // Callback lists have no independent byte count; the fixed cap prevents an unterminated hostile array
            // from scanning an entire sparse image while still allowing unusually large legitimate lists.
            for (std::uint32_t callback_index = 0; callback_index < 4096; ++callback_index) {
                const auto delta = static_cast<std::uint64_t>(callback_index) * (storage_.optional.pe32_plus ? 8U : 4U);
                if (delta > std::numeric_limits<Rva>::max() ||
                    *callback_rva > std::numeric_limits<Rva>::max() - delta) {
                    const auto pointer_rva = *callback_rva;
                    return parse_failure<void>(ParseErrorCode::invalid_directory, pointer_rva,
                                               "TLS callback array overflows");
                }
                const auto pointer_rva = *callback_rva + static_cast<Rva>(delta);
                auto callback = read_pointer(pointer_rva);
                if (!callback) {
                    return parse_failure<void>(ParseErrorCode::invalid_directory, pointer_rva,
                                               "TLS callback array is unmapped or unterminated");
                }
                if (*callback == 0) {
                    tls_callback_terminated_ = true;
                    break;
                }
                tls.callback_addresses.push_back(*callback);
                if (callback_index + 1 == 4096) {
                    return parse_failure<void>(ParseErrorCode::limit_exceeded, pointer_rva,
                                               "TLS callback array exceeds the configured limit");
                }
            }
        }
        storage_.tls = std::move(tls);
        return {};
    }

    // Related sources:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/LoadConfigDataDirectory.java and
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/LoadConfigDirectory.java
    /// Parses the versioned load-config directory fields available in this image.
    /// @param directory_value Populated load-config slot; record-size fields further constrain versioned reads.
    /// @return Success after all fields wholly available in the bounded record are copied or decoded.
    /// Failure: Returns a directory error for an invalid fixed header or an out-of-range mapped record.
    /// @post Stores both recognized values and bounded raw bytes so consumers can inspect fields not modeled here.
    [[nodiscard]] std::expected<void, ParseError> parse_load_config(const DataDirectory& directory_value) {
        if (directory_value.size < 4) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "Load-config directory lacks its size field");
        }
        auto declared_size = mapped_u32(directory_value.rva);
        if (!declared_size || *declared_size < 4) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "Load-config size is invalid");
        }
        const auto available = std::min<std::uint32_t>(*declared_size, directory_value.size);
        // Load-config structures grow over time; optional reads return empty when an older or truncated record does
        // not contain the full field, preserving the supported prefix instead of reading adjacent image data.
        auto u16 = [&](std::uint32_t offset) -> std::optional<std::uint16_t> {
            return offset <= available && 2 <= available - offset ? mapped_u16(directory_value.rva + offset)
                                                                  : std::nullopt;
        };
        auto u32 = [&](std::uint32_t offset) -> std::optional<std::uint32_t> {
            return offset <= available && 4 <= available - offset ? mapped_u32(directory_value.rva + offset)
                                                                  : std::nullopt;
        };
        auto pointer = [&](std::uint32_t offset) -> std::optional<Va> {
            if (offset > available || (storage_.optional.pe32_plus ? 8U : 4U) > available - offset) {
                return std::nullopt;
            }
            return storage_.optional.pe32_plus
                       ? mapped_u64(directory_value.rva + offset)
                       : mapped_u32(directory_value.rva + offset).transform([](std::uint32_t value) {
                             return static_cast<Va>(value);
                         });
        };
        LoadConfigDirectory config;
        config.size = *declared_size;
        config.available_size = available;
        config.raw_bytes.reserve(available);
        for (std::uint32_t index = 0; index < available; ++index) {
            auto byte = mapped_byte(directory_value.rva + index);
            if (!byte) {
                // Keep only the contiguous mapped prefix; field decoders below independently require complete fields.
                break;
            }
            config.raw_bytes.push_back(*byte);
        }
        if (auto value = u32(4)) {
            config.time_date_stamp = *value;
        }
        if (auto value = u16(8)) {
            config.major_version = *value;
        }
        if (auto value = u16(10)) {
            config.minor_version = *value;
        }
        if (auto value = u32(20)) {
            config.critical_section_default_timeout = *value;
        }
        const std::uint32_t security_cookie_offset = storage_.optional.pe32_plus ? 88 : 60;
        const std::uint32_t seh_table_offset = storage_.optional.pe32_plus ? 96 : 64;
        const std::uint32_t seh_count_offset = storage_.optional.pe32_plus ? 104 : 68;
        const std::uint32_t guard_check_offset = storage_.optional.pe32_plus ? 112 : 72;
        const std::uint32_t guard_dispatch_offset = storage_.optional.pe32_plus ? 120 : 76;
        const std::uint32_t guard_table_offset = storage_.optional.pe32_plus ? 128 : 80;
        const std::uint32_t guard_count_offset = storage_.optional.pe32_plus ? 136 : 84;
        const std::uint32_t guard_flags_offset = storage_.optional.pe32_plus ? 144 : 88;
        // CodeIntegrity is a 12-byte field between GuardFlags and the fields below.
        // Related source:
        // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/LoadConfigDirectory.java
        const std::uint32_t address_taken_table_offset = storage_.optional.pe32_plus ? 160 : 104;
        const std::uint32_t address_taken_count_offset = storage_.optional.pe32_plus ? 168 : 108;
        const std::uint32_t long_jump_table_offset = storage_.optional.pe32_plus ? 176 : 112;
        const std::uint32_t long_jump_count_offset = storage_.optional.pe32_plus ? 184 : 116;
        const std::uint32_t dynamic_reloc_offset = storage_.optional.pe32_plus ? 192 : 120;
        const std::uint32_t chpe_offset = storage_.optional.pe32_plus ? 200 : 124;
        const std::uint32_t guard_rf_failure_offset = storage_.optional.pe32_plus ? 208 : 128;
        const std::uint32_t guard_rf_pointer_offset = storage_.optional.pe32_plus ? 216 : 132;
        const std::uint32_t dynamic_reloc_table_offset = storage_.optional.pe32_plus ? 224 : 136;
        const std::uint32_t dynamic_reloc_section_offset = storage_.optional.pe32_plus ? 228 : 140;
        const std::uint32_t guard_rf_verify_offset = storage_.optional.pe32_plus ? 232 : 144;
        if (auto value = pointer(security_cookie_offset)) {
            config.security_cookie = *value;
        }
        if (auto value = pointer(seh_table_offset)) {
            config.se_handler_table = *value;
        }
        if (auto value = pointer(seh_count_offset)) {
            config.se_handler_count = *value;
        }
        if (auto value = pointer(guard_check_offset)) {
            config.guard_cf_check_function_pointer = *value;
        }
        if (auto value = pointer(guard_dispatch_offset)) {
            config.guard_cf_dispatch_function_pointer = *value;
        }
        if (auto value = pointer(guard_table_offset)) {
            config.guard_cf_function_table = *value;
        }
        if (auto value = pointer(guard_count_offset)) {
            config.guard_cf_function_count = *value;
        }
        if (auto value = u32(guard_flags_offset)) {
            config.guard_flags = *value;
        }
        if (auto value = pointer(address_taken_table_offset)) {
            config.guard_address_taken_iat_entry_table = *value;
        }
        if (auto value = pointer(address_taken_count_offset)) {
            config.guard_address_taken_iat_entry_count = *value;
        }
        if (auto value = pointer(long_jump_table_offset)) {
            config.guard_long_jump_target_table = *value;
        }
        if (auto value = pointer(long_jump_count_offset)) {
            config.guard_long_jump_target_count = *value;
        }
        if (auto value = pointer(dynamic_reloc_offset)) {
            config.dynamic_value_reloc_table = *value;
        }
        if (auto value = pointer(chpe_offset)) {
            config.chpe_metadata_pointer = *value;
        }
        if (auto value = pointer(guard_rf_failure_offset)) {
            config.guard_rf_failure_routine = *value;
        }
        if (auto value = pointer(guard_rf_pointer_offset)) {
            config.guard_rf_failure_routine_function_pointer = *value;
        }
        if (auto value = u32(dynamic_reloc_table_offset)) {
            config.dynamic_value_reloc_table_offset = *value;
        }
        if (auto value = u16(dynamic_reloc_section_offset)) {
            config.dynamic_value_reloc_table_section = *value;
        }
        if (auto value = pointer(guard_rf_verify_offset)) {
            config.guard_rf_verify_stack_pointer_function_pointer = *value;
        }
        storage_.load_config = std::move(config);
        return {};
    }

    // Related sources:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ResourceDataDirectory.java,
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/resource/ResourceDirectory.java,
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/resource/ResourceDataEntry.java
    /// Traverses the resource tree and decodes all resource leaves.
    /// @param directory_value Populated resource slot used as the base and upper bound for relative child offsets.
    /// @return Success after bounded depth-first traversal reaches all valid data leaves.
    /// Failure: Returns a resource error for cycles/depth overflow, invalid name/data offsets, or unmapped payload
    /// ranges.
    /// @post Stores a flattened leaf list; payload bytes remain in the mapped image and are read on demand.
    [[nodiscard]] std::expected<void, ParseError> parse_resources(const DataDirectory& directory_value) {
        resource_node_count_ = 0;
        resource_named_identifier_count_ = 0;
        resource_numeric_identifier_count_ = 0;
        resource_depth_rejection_count_ = 0;
        resource_cycle_rejection_count_ = 0;
        resource_maximum_depth_ = 0;
        resource_payload_bytes_ = 0;
        if (directory_value.size < 16) {
            return parse_failure<void>(ParseErrorCode::invalid_resource, directory_value.rva,
                                       "Resource directory is shorter than its root header");
        }
        if (directory_value.rva > std::numeric_limits<Rva>::max() - directory_value.size) {
            return parse_failure<void>(ParseErrorCode::invalid_resource, directory_value.rva,
                                       "Resource directory overflows the RVA space");
        }
        auto root_characteristics = mapped_u32(directory_value.rva);
        auto root_timestamp = mapped_u32(directory_value.rva + 4);
        auto root_major = mapped_u16(directory_value.rva + 8);
        auto root_minor = mapped_u16(directory_value.rva + 10);
        auto root_named = mapped_u16(directory_value.rva + 12);
        auto root_ids = mapped_u16(directory_value.rva + 14);
        if (!root_characteristics || !root_timestamp || !root_major || !root_minor || !root_named || !root_ids) {
            return parse_failure<void>(ParseErrorCode::invalid_resource, directory_value.rva,
                                       "Resource root header is unmapped");
        }
        ResourceDirectory resources;
        resources.characteristics = *root_characteristics;
        resources.time_date_stamp = *root_timestamp;
        resources.major_version = *root_major;
        resources.minor_version = *root_minor;
        resources.number_of_named_entries = *root_named;
        resources.number_of_id_entries = *root_ids;
        // Track only nodes on the active recursion path: this rejects cycles but still permits two parents to
        // reference the same well-formed subtree without mistaking legal sharing for recursion.
        std::unordered_set<std::uint32_t> active_directories;

        auto resource_string = [&](std::uint32_t relative) -> std::expected<std::string, ParseError> {
            if (relative > directory_value.size - 2) {
                return parse_failure<std::string>(ParseErrorCode::invalid_resource, directory_value.rva + relative,
                                                  "Resource name offset is outside the directory");
            }
            auto length = mapped_u16(directory_value.rva + relative);
            if (!length || *length > (directory_value.size - relative - 2) / 2) {
                return parse_failure<std::string>(ParseErrorCode::invalid_resource, directory_value.rva + relative,
                                                  "Resource UTF-16 name is truncated");
            }
            std::vector<std::uint16_t> code_units;
            code_units.reserve(*length);
            for (std::uint32_t index = 0; index < *length; ++index) {
                auto value = mapped_u16(directory_value.rva + relative + 2 + index * 2U);
                if (!value) {
                    return parse_failure<std::string>(ParseErrorCode::invalid_resource, directory_value.rva + relative,
                                                      "Resource UTF-16 name is unmapped");
                }
                code_units.push_back(*value);
            }
            return utf16_to_utf8(code_units);
        };
        auto resource_identifier = [&](std::uint32_t raw) -> std::expected<ResourceIdentifier, ParseError> {
            ResourceIdentifier identifier;
            // The high bit distinguishes a directory-relative UTF-16 name offset from an integer resource ID.
            if ((raw & 0x80000000U) != 0) {
                auto name = resource_string(raw & 0x7fffffffU);
                if (!name) {
                    return std::unexpected(name.error());
                }
                identifier.named = true;
                identifier.name = std::move(*name);
            } else {
                identifier.id = raw;
            }
            return identifier;
        };
        using Path = std::vector<ResourceIdentifier>;
        std::function<std::expected<void, ParseError>(std::uint32_t, const Path&, std::uint32_t)> walk;
        walk = [&](std::uint32_t relative, const Path& path, std::uint32_t depth) -> std::expected<void, ParseError> {
            if (depth > options_.maximum_resource_depth) {
                ++resource_depth_rejection_count_;
                return parse_failure<void>(ParseErrorCode::limit_exceeded, directory_value.rva + relative,
                                           "Resource directory depth exceeds the configured limit");
            }
            if (relative > directory_value.size - 16) {
                return parse_failure<void>(ParseErrorCode::invalid_resource, directory_value.rva + relative,
                                           "Resource directory node is outside its declared extent");
            }
            if (!active_directories.insert(relative).second) {
                ++resource_cycle_rejection_count_;
                return parse_failure<void>(ParseErrorCode::invalid_resource, directory_value.rva + relative,
                                           "Resource directory contains a cycle");
            }
            ++resource_node_count_;
            resource_maximum_depth_ = std::max(resource_maximum_depth_, static_cast<std::size_t>(depth + 1U));
            // Entry arrays follow their node header and must fit inside the root directory's declared extent.
            auto named = mapped_u16(directory_value.rva + relative + 12);
            auto ids = mapped_u16(directory_value.rva + relative + 14);
            if (!named || !ids ||
                static_cast<std::uint32_t>(*named) + *ids > (directory_value.size - relative - 16) / 8) {
                active_directories.erase(relative);
                return parse_failure<void>(ParseErrorCode::invalid_resource, directory_value.rva + relative,
                                           "Resource directory entry array is truncated");
            }
            const auto entry_count = static_cast<std::uint32_t>(*named) + *ids;
            for (std::uint32_t index = 0; index < entry_count; ++index) {
                const auto entry_relative = relative + 16 + index * 8U;
                auto raw_name = mapped_u32(directory_value.rva + entry_relative);
                auto raw_data = mapped_u32(directory_value.rva + entry_relative + 4);
                if (!raw_name || !raw_data) {
                    active_directories.erase(relative);
                    return parse_failure<void>(ParseErrorCode::invalid_resource, directory_value.rva + entry_relative,
                                               "Resource directory entry is unmapped");
                }
                auto identifier = resource_identifier(*raw_name);
                if (!identifier) {
                    active_directories.erase(relative);
                    return std::unexpected(identifier.error());
                }
                if (identifier->named) {
                    ++resource_named_identifier_count_;
                } else {
                    ++resource_numeric_identifier_count_;
                }
                Path next_path = path;
                next_path.push_back(std::move(*identifier));
                // The high bit marks another directory node; otherwise the low 31 bits identify a data-entry record.
                if ((*raw_data & 0x80000000U) != 0) {
                    auto child = walk(*raw_data & 0x7fffffffU, next_path, depth + 1);
                    if (!child) {
                        active_directories.erase(relative);
                        return std::unexpected(child.error());
                    }
                    continue;
                }
                const auto data_relative = *raw_data;
                if (data_relative > directory_value.size - 16) {
                    active_directories.erase(relative);
                    return parse_failure<void>(ParseErrorCode::invalid_resource, directory_value.rva + data_relative,
                                               "Resource data entry is outside the directory");
                }
                auto data_rva = mapped_u32(directory_value.rva + data_relative);
                auto data_size = mapped_u32(directory_value.rva + data_relative + 4);
                auto code_page = mapped_u32(directory_value.rva + data_relative + 8);
                auto reserved = mapped_u32(directory_value.rva + data_relative + 12);
                if (!data_rva || !data_size || !code_page || !reserved || next_path.empty()) {
                    active_directories.erase(relative);
                    return parse_failure<void>(ParseErrorCode::invalid_resource, directory_value.rva + data_relative,
                                               "Resource data entry is malformed");
                }
                ResourceLeaf leaf;
                leaf.type = next_path.size() > 0 ? next_path[0] : ResourceIdentifier{};
                leaf.name = next_path.size() > 1 ? next_path[1] : ResourceIdentifier{};
                leaf.language = next_path.size() > 2 ? next_path[2] : ResourceIdentifier{};
                leaf.data_rva = *data_rva;
                leaf.size = *data_size;
                leaf.code_page = *code_page;
                leaf.reserved = *reserved;
                if (leaf.size != 0) {
                    // Resource payload reads promise serialized bytes from the image; a SizeOfImage-only zero-fill
                    // range is not a valid resource payload even though ordinary mapped memory can expose that tail.
                    if (leaf.data_rva > storage_.optional.size_of_image ||
                        leaf.size > storage_.optional.size_of_image - leaf.data_rva) {
                        active_directories.erase(relative);
                        return parse_failure<void>(ParseErrorCode::invalid_resource, leaf.data_rva,
                                                   "Resource payload exceeds SizeOfImage");
                    }
                    leaf.file_offset = raw_offset_for_rva(leaf.data_rva);
                    if (!leaf.file_offset || !valid_range(*leaf.file_offset, leaf.size, reader_.bytes().size())) {
                        active_directories.erase(relative);
                        return parse_failure<void>(ParseErrorCode::invalid_resource, leaf.data_rva,
                                                   "Resource payload is not file-backed");
                    }
                }
                resource_payload_bytes_ += leaf.size;
                resources.leaves.push_back(std::move(leaf));
            }
            active_directories.erase(relative);
            return {};
        };
        auto result = walk(0, {}, 0);
        if (!result) {
            return std::unexpected(result.error());
        }
        storage_.resources = std::move(resources);
        return {};
    }

    // Related sources:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/SecurityDataDirectory.java and
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/SecurityCertificate.java
    /// Parses file-offset Authenticode certificates.
    /// @param directory_value Security slot whose address field is a file offset rather than an RVA.
    /// @return Success after each aligned WIN_CERTIFICATE record fits in the declared file range.
    /// Failure: Returns a certificate error for invalid lengths, truncation, or an invalid security-directory file
    /// range.
    /// @post Copies certificate payload bytes separately; certificate records are not added to mapped image regions.
    [[nodiscard]] std::expected<void, ParseError> parse_security(const DataDirectory& directory_value) {
        std::uint32_t offset = 0;
        while (offset < directory_value.size) {
            const FileOffset certificate_offset = static_cast<FileOffset>(directory_value.rva) + offset;
            if (directory_value.size - offset < 8 || !valid_range(certificate_offset, 8, reader_.bytes().size())) {
                return parse_failure<void>(ParseErrorCode::invalid_certificate, certificate_offset,
                                           "Certificate header is truncated");
            }
            auto length = reader_.u32(certificate_offset, "certificate length");
            auto revision = reader_.u16(certificate_offset + 4, "certificate revision");
            auto type = reader_.u16(certificate_offset + 6, "certificate type");
            if (!length || !revision || !type || *length < 8 || *length > directory_value.size - offset ||
                !valid_range(certificate_offset, *length, reader_.bytes().size())) {
                return parse_failure<void>(ParseErrorCode::invalid_certificate, certificate_offset,
                                           "Certificate length is invalid");
            }
            SecurityCertificate certificate;
            certificate.length = *length;
            certificate.revision = *revision;
            certificate.type = *type;
            certificate.file_offset = certificate_offset;
            auto bytes = reader_.span(certificate.file_offset + 8, *length - 8, "certificate bytes");
            if (!bytes) {
                return std::unexpected(bytes.error());
            }
            certificate.certificate_bytes.assign(bytes->begin(), bytes->end());
            storage_.certificates.push_back(std::move(certificate));
            const auto aligned_length = (static_cast<std::uint64_t>(*length) + 7U) & ~7ULL;
            // Certificates are eight-byte aligned between records; accept a final record ending exactly at the
            // directory boundary even when no trailing alignment padding is present in the declared range.
            if (aligned_length > directory_value.size - offset) {
                if (offset + *length == directory_value.size) {
                    break;
                }
                return parse_failure<void>(ParseErrorCode::invalid_certificate, certificate_offset,
                                           "Certificate alignment exceeds the directory");
            }
            offset += static_cast<std::uint32_t>(aligned_length);
        }
        return {};
    }

    // Related source:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/BoundImportDataDirectory.java
    /// Parses bound import descriptors and their forwarder references.
    /// @param directory_value Populated bound-import slot whose names use offsets relative to this directory base.
    /// @return Success at a zero terminator or when no complete descriptor remains; trailing sub-record bytes are
    /// ignored. Failure: Returns a directory error for malformed name offsets or truncated declared forwarder-reference
    /// records.
    /// @post Stores decoded module names and references in descriptor order without rebinding imports.
    [[nodiscard]] std::expected<void, ParseError> parse_bound_imports(const DataDirectory& directory_value) {
        std::uint32_t offset = 0;
        while (offset + 8 <= directory_value.size) {
            auto timestamp = mapped_u32(directory_value.rva + offset);
            auto name_offset = mapped_u16(directory_value.rva + offset + 4);
            auto forwarder_count = mapped_u16(directory_value.rva + offset + 6);
            if (!timestamp || !name_offset || !forwarder_count) {
                return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva + offset,
                                           "Bound-import descriptor is unmapped");
            }
            if (*timestamp == 0 && *name_offset == 0 && *forwarder_count == 0) {
                return {};
            }
            if (*name_offset >= directory_value.size) {
                return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva + offset,
                                           "Bound-import module name is outside the directory");
            }
            auto module_name = mapped_string(directory_value.rva + *name_offset, directory_value.size - *name_offset,
                                             "bound-import module name");
            if (!module_name) {
                return std::unexpected(module_name.error());
            }
            BoundImport descriptor;
            descriptor.time_date_stamp = *timestamp;
            descriptor.module_name_offset = *name_offset;
            descriptor.number_of_forwarder_refs = *forwarder_count;
            descriptor.module_name = std::move(*module_name);
            const auto refs_offset = offset + 8;
            // Reference records immediately follow their parent descriptor, while their names remain offsets from
            // the start of the complete bound-import directory.
            if (*forwarder_count > (directory_value.size - refs_offset) / 8) {
                return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva + refs_offset,
                                           "Bound-import forwarder references are truncated");
            }
            for (std::uint32_t ref_index = 0; ref_index < *forwarder_count; ++ref_index) {
                const auto ref = refs_offset + ref_index * 8U;
                auto ref_name_offset = mapped_u16(directory_value.rva + ref + 4);
                if (!ref_name_offset || *ref_name_offset >= directory_value.size) {
                    return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva + ref,
                                               "Bound-import forwarder name is invalid");
                }
                auto ref_name = mapped_string(directory_value.rva + *ref_name_offset,
                                              directory_value.size - *ref_name_offset, "bound-import forwarder name");
                if (!ref_name) {
                    return std::unexpected(ref_name.error());
                }
                descriptor.forwarder_modules.push_back(std::move(*ref_name));
            }
            storage_.bound_imports.push_back(std::move(descriptor));
            offset = refs_offset + *forwarder_count * 8U;
        }
        return {};
    }

    // Related source:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/DelayImportDataDirectory.java
    /// Parses delay-import descriptors and their thunk tables.
    /// @param directory_value Populated delay-import slot bounded by its declared extent.
    /// @return Success after the all-zero descriptor terminator and each referenced thunk table are validated.
    /// Failure: Returns an import/directory error when descriptor attributes, address normalization, or thunks are
    /// invalid.
    /// @post Stores delay-load metadata without loading DLLs or modifying IAT slots.
    [[nodiscard]] std::expected<void, ParseError> parse_delay_imports(const DataDirectory& directory_value) {
        constexpr std::uint32_t descriptor_size = 32;
        if (directory_value.rva > std::numeric_limits<Rva>::max() - directory_value.size) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "Delay-import directory overflows the RVA space");
        }
        bool terminated = false;
        auto resolve = [&](std::uint32_t value, bool uses_rva) -> std::optional<Rva> {
            // Delay-import descriptors support both modern image-relative fields and legacy preferred VAs; normalize
            // both encodings here so every subsequent table/string lookup uses the common RVA-based mapper.
            return uses_rva ? (value < storage_.optional.size_of_image ? std::optional<Rva>(value) : std::nullopt)
                            : rva_for_va(value);
        };
        for (std::uint32_t offset = 0; directory_value.size - offset >= descriptor_size; offset += descriptor_size) {
            const auto rva = directory_value.rva + offset;
            auto attributes = mapped_u32(rva);
            auto name = mapped_u32(rva + 4);
            auto module_handle = mapped_u32(rva + 8);
            auto iat = mapped_u32(rva + 12);
            auto int_table = mapped_u32(rva + 16);
            auto bound_iat = mapped_u32(rva + 20);
            auto unload_iat = mapped_u32(rva + 24);
            auto timestamp = mapped_u32(rva + 28);
            if (!attributes || !name || !module_handle || !iat || !int_table || !bound_iat || !unload_iat ||
                !timestamp) {
                return parse_failure<void>(ParseErrorCode::invalid_directory, rva,
                                           "Delay-import descriptor is unmapped");
            }
            if (*attributes == 0 && *name == 0 && *module_handle == 0 && *iat == 0 && *int_table == 0 &&
                *bound_iat == 0 && *unload_iat == 0 && *timestamp == 0) {
                terminated = true;
                break;
            }
            const bool uses_rva = (*attributes & 1U) != 0;
            auto name_rva = resolve(*name, uses_rva);
            auto iat_rva = resolve(*iat, uses_rva);
            auto int_rva = resolve(*int_table, uses_rva);
            const auto resolve_optional = [&](std::uint32_t value) -> std::optional<Rva> {
                return value == 0 ? std::optional<Rva>(0) : resolve(value, uses_rva);
            };
            auto module_handle_rva = resolve_optional(*module_handle);
            auto bound_iat_rva = resolve_optional(*bound_iat);
            auto unload_iat_rva = resolve_optional(*unload_iat);
            if (!name_rva || !iat_rva || !int_rva || !module_handle_rva || !bound_iat_rva || !unload_iat_rva) {
                return parse_failure<void>(ParseErrorCode::invalid_directory, rva,
                                           "Delay-import descriptor contains an invalid RVA/VA");
            }
            auto dll_name = mapped_string(*name_rva, 1U << 16, "delay-import DLL name");
            if (!dll_name) {
                return std::unexpected(dll_name.error());
            }
            DelayImportDescriptor descriptor;
            descriptor.attributes = *attributes;
            descriptor.dll_name = std::move(*dll_name);
            descriptor.name_rva = *name_rva;
            descriptor.module_handle_rva = *module_handle_rva;
            descriptor.import_address_table_rva = *iat_rva;
            descriptor.import_name_table_rva = *int_rva;
            descriptor.bound_import_address_table_rva = *bound_iat_rva;
            descriptor.unload_information_table_rva = *unload_iat_rva;
            descriptor.time_date_stamp = *timestamp;
            descriptor.uses_rva = uses_rva;
            auto thunks =
                parse_thunks(descriptor.symbols, *int_rva, *iat_rva, options_.maximum_directory_entries, !uses_rva);
            if (!thunks) {
                return std::unexpected(thunks.error());
            }
            storage_.delay_imports.push_back(std::move(descriptor));
        }
        if (!terminated) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva + directory_value.size,
                                       "Delay-import descriptor array has no null terminator");
        }
        return {};
    }

    // Related sources:
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/COMDescriptorDataDirectory.java and
    // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageCor20Header.java
    /// Parses the optional managed COM descriptor.
    /// @param directory_value Populated CLR/COM slot; the declared record size gates fields present in the format.
    /// @return Success after the fixed descriptor fields fit within the directory and mapped image.
    /// Failure: Returns a directory error for an incomplete header or invalid field range.
    /// @post Stores managed-image metadata without parsing CLR metadata streams.
    [[nodiscard]] std::expected<void, ParseError> parse_clr(const DataDirectory& directory_value) {
        // Related source:
        // ../../../Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageCor20Header.java The Java
        // model exposes the fixed 72-byte IMAGE_COR20_HEADER, while the cb field is the authoritative bound for newer
        // or malformed headers. Never decode fields past either bound.
        if (directory_value.size < 4) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "CLR directory lacks its cb field");
        }
        auto size = mapped_u32(directory_value.rva);
        if (!size || *size < 72 || directory_value.size < 72 || *size > directory_value.size) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "CLR cb does not declare the complete IMAGE_COR20_HEADER");
        }
        const auto available = std::min(*size, directory_value.size);
        auto bounded_u16 = [&](std::uint32_t offset) -> std::optional<std::uint16_t> {
            if (offset > available || 2 > available - offset ||
                directory_value.rva > std::numeric_limits<Rva>::max() - offset) {
                return std::nullopt;
            }
            return mapped_u16(directory_value.rva + offset);
        };
        auto bounded_u32 = [&](std::uint32_t offset) -> std::optional<std::uint32_t> {
            if (offset > available || 4 > available - offset ||
                directory_value.rva > std::numeric_limits<Rva>::max() - offset) {
                return std::nullopt;
            }
            return mapped_u32(directory_value.rva + offset);
        };
        auto major = bounded_u16(4);
        auto minor = bounded_u16(6);
        auto metadata_rva = bounded_u32(8);
        auto metadata_size = bounded_u32(12);
        auto flags = bounded_u32(16);
        auto entry_point = bounded_u32(20);
        auto resources_rva = bounded_u32(24);
        auto resources_size = bounded_u32(28);
        auto strong_name_rva = bounded_u32(32);
        auto strong_name_size = bounded_u32(36);
        auto code_manager_rva = bounded_u32(40);
        auto code_manager_size = bounded_u32(44);
        auto vtable_rva = bounded_u32(48);
        auto vtable_size = bounded_u32(52);
        auto export_jumps_rva = bounded_u32(56);
        auto export_jumps_size = bounded_u32(60);
        auto native_header_rva = bounded_u32(64);
        auto native_header_size = bounded_u32(68);
        if (!major || !minor || !metadata_rva || !metadata_size || !flags || !entry_point || !resources_rva ||
            !resources_size || !strong_name_rva || !strong_name_size || !code_manager_rva || !code_manager_size ||
            !vtable_rva || !vtable_size || !export_jumps_rva || !export_jumps_size || !native_header_rva ||
            !native_header_size) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, directory_value.rva,
                                       "CLR header is unmapped");
        }
        ClrHeader clr;
        clr.size = *size;
        clr.major_runtime_version = *major;
        clr.minor_runtime_version = *minor;
        clr.metadata_rva = *metadata_rva;
        clr.metadata_size = *metadata_size;
        clr.flags = *flags;
        clr.entry_point_is_native = (*flags & 0x10U) != 0;
        clr.entry_point_token_or_rva = *entry_point;
        clr.resources_rva = *resources_rva;
        clr.resources_size = *resources_size;
        clr.strong_name_signature_rva = *strong_name_rva;
        clr.strong_name_signature_size = *strong_name_size;
        clr.code_manager_table_rva = *code_manager_rva;
        clr.code_manager_table_size = *code_manager_size;
        clr.vtable_fixups_rva = *vtable_rva;
        clr.vtable_fixups_size = *vtable_size;
        clr.export_address_table_jumps_rva = *export_jumps_rva;
        clr.export_address_table_jumps_size = *export_jumps_size;
        clr.managed_native_header_rva = *native_header_rva;
        clr.managed_native_header_size = *native_header_size;
        storage_.clr_header = std::move(clr);
        return {};
    }

    /// Parses the optional COFF symbol/string tables.
    /// @return Success when no table is declared or when symbols, auxiliary counts, and the string table are valid.
    /// Failure: Returns a directory error for truncated records, invalid string offsets, excessive counts, or malformed
    /// names.
    /// @post Appends primary symbols and may resolve slash-prefixed long section names from the COFF string table.
    [[nodiscard]] std::expected<void, ParseError> parse_coff_symbols() {
        if (storage_.coff.pointer_to_symbol_table == 0 || storage_.coff.number_of_symbols == 0) {
            return {};
        }
        constexpr std::uint64_t symbol_size = 18;
        if (storage_.coff.number_of_symbols > options_.maximum_directory_entries ||
            multiply_overflow(storage_.coff.number_of_symbols, symbol_size) ||
            !valid_range(storage_.coff.pointer_to_symbol_table,
                         static_cast<std::uint64_t>(storage_.coff.number_of_symbols) * symbol_size,
                         reader_.bytes().size())) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, storage_.coff.pointer_to_symbol_table,
                                       "COFF symbol table is outside the input or exceeds the configured limit");
        }
        const FileOffset string_table_offset =
            storage_.coff.pointer_to_symbol_table +
            static_cast<std::uint64_t>(storage_.coff.number_of_symbols) * symbol_size;
        auto string_table_size = reader_.u32(string_table_offset, "COFF string-table size");
        if (!string_table_size || *string_table_size < 4 ||
            !valid_range(string_table_offset, *string_table_size, reader_.bytes().size())) {
            return parse_failure<void>(ParseErrorCode::invalid_directory, string_table_offset,
                                       "COFF string table is truncated");
        }
        coff_string_table_present_ = true;
        auto read_symbol_name = [&](FileOffset offset) -> std::expected<std::string, ParseError> {
            auto name_bytes = reader_.span(offset, 8, "COFF symbol name");
            if (!name_bytes) {
                return std::unexpected(name_bytes.error());
            }
            // COFF stores short names inline; a zero first DWORD switches the union to a string-table offset.
            const auto zero = std::find(name_bytes->begin(), name_bytes->begin() + 4, Byte{0});
            if (zero != name_bytes->begin()) {
                const auto end = std::find(name_bytes->begin(), name_bytes->end(), Byte{0});
                return std::string(reinterpret_cast<const char*>(name_bytes->data()),
                                   static_cast<std::size_t>(std::distance(name_bytes->begin(), end)));
            }
            auto string_offset = reader_.u32(offset + 4, "COFF long-name offset");
            if (!string_offset || *string_offset < 4 || *string_offset >= *string_table_size) {
                return parse_failure<std::string>(ParseErrorCode::invalid_directory, offset,
                                                  "COFF symbol string offset is invalid");
            }
            // The encoded offset is relative to the string data after its four-byte total-size word, while
            // string_table_offset itself points at that size word.
            return read_file_string(reader_, string_table_offset + *string_offset - 4,
                                    *string_table_size - *string_offset, "COFF symbol name");
        };
        for (std::uint32_t index = 0; index < storage_.coff.number_of_symbols;) {
            const FileOffset symbol_offset =
                storage_.coff.pointer_to_symbol_table + static_cast<std::uint64_t>(index) * symbol_size;
            auto name = read_symbol_name(symbol_offset);
            auto value = reader_.u32(symbol_offset + 8, "COFF symbol value");
            auto section_number = reader_.u16(symbol_offset + 12, "COFF symbol section");
            auto type = reader_.u16(symbol_offset + 14, "COFF symbol type");
            auto storage_class = reader_.u8(symbol_offset + 16, "COFF symbol storage class");
            auto auxiliary_count = reader_.u8(symbol_offset + 17, "COFF symbol auxiliary count");
            if (!name || !value || !section_number || !type || !storage_class || !auxiliary_count) {
                return parse_failure<void>(ParseErrorCode::invalid_directory, symbol_offset,
                                           "COFF symbol record is malformed");
            }
            CoffSymbol symbol;
            symbol.name = std::move(*name);
            symbol.value = *value;
            symbol.section_number = static_cast<std::int16_t>(*section_number);
            symbol.type = *type;
            symbol.storage_class = *storage_class;
            symbol.auxiliary_count = *auxiliary_count;
            symbol.file_offset = symbol_offset;
            storage_.coff_symbols.push_back(std::move(symbol));
            if (*auxiliary_count > storage_.coff.number_of_symbols - index - 1) {
                return parse_failure<void>(ParseErrorCode::invalid_directory, symbol_offset + 17,
                                           "COFF auxiliary-symbol count exceeds the table");
            }
            // Auxiliary records count in the table header but belong to the preceding primary symbol, so skip them
            // as one group rather than exposing their bytes as independent symbols.
            index += 1 + *auxiliary_count;
        }
        for (auto& section : storage_.sections) {
            if (section.name.size() > 1 && section.name.front() == '/') {
                try {
                    // Long COFF section names use a slash followed by a decimal string-table offset in the fixed
                    // eight-byte section-name field; malformed producer text is reported with the section location.
                    const auto string_offset = static_cast<std::uint32_t>(std::stoul(section.name.substr(1)));
                    if (string_offset >= 4 && string_offset < *string_table_size) {
                        auto name = read_file_string(reader_, string_table_offset + string_offset - 4,
                                                     *string_table_size - string_offset, "COFF section name");
                        if (name) {
                            section.name = std::move(*name);
                        }
                    }
                } catch (const std::exception&) {
                    return parse_failure<void>(ParseErrorCode::invalid_directory, section.raw_offset,
                                               "COFF section name offset is not numeric");
                }
            }
        }
        return {};
    }

    /// Resolves an RVA to raw bytes during parsing.
    /// @param rva Image-relative position whose original file-backed byte is requested.
    /// @return File offset in headers/section raw bytes, or empty for virtual-only tails and unmapped image gaps.
    /// @post Performs no mutation; unlike public conversion it returns optional to support best-effort metadata fields.
    [[nodiscard]] std::optional<FileOffset> raw_offset_for_rva(Rva rva) const {
        if (rva < storage_.optional.size_of_headers && rva < reader_.bytes().size()) {
            return rva;
        }
        for (const auto& section : storage_.sections) {
            if (section.file_backed_size != 0 && rva >= section.virtual_address &&
                rva - section.virtual_address < section.file_backed_size) {
                return section.raw_offset + (rva - section.virtual_address);
            }
        }
        return std::nullopt;
    }

    /// Resolves a virtual address to an RVA during parsing.
    /// @param va Preferred virtual address, interpreted relative to this image's declared ImageBase.
    /// @return In-image 32-bit RVA, or empty when the base subtraction, width, or SizeOfImage bound is invalid.
    [[nodiscard]] std::optional<Rva> rva_for_va(Va va) const {
        if (va < storage_.optional.image_base || va - storage_.optional.image_base > 0xffffffffULL) {
            return std::nullopt;
        }
        const auto rva = static_cast<Rva>(va - storage_.optional.image_base);
        return rva < storage_.optional.size_of_image ? std::optional<Rva>(rva) : std::nullopt;
    }

    /// Reads a mapped byte during directory parsing.
    /// @param rva In-image relative byte position.
    /// @return Byte when the address is inside headers or a section's loaded extent, including zero-fill; empty for
    /// gaps.
    [[nodiscard]] std::optional<Byte> mapped_byte(Rva rva) const {
        if (rva >= storage_.mapped_image.size()) {
            return std::nullopt;
        }
        const bool mapped = rva < storage_.optional.size_of_headers ||
                            std::any_of(
                                storage_.sections.begin(), storage_.sections.end(),
                                [rva](const Section& section) {
                                    return section.loaded_size != 0 && rva >= section.aligned_virtual_address &&
                                           rva - section.aligned_virtual_address < section.loaded_size;
                                });
        return mapped ? std::optional<Byte>(storage_.mapped_image[rva]) : std::nullopt;
    }

    /// Reads a little-endian integer from mapped image bytes.
    /// @param rva First mapped byte of the two-byte field; arithmetic at the RVA limit is rejected.
    /// @return Decoded little-endian value only when both bytes are mapped.
    [[nodiscard]] std::optional<std::uint16_t> mapped_u16(Rva rva) const {
        auto first = mapped_byte(rva);
        auto second = rva != std::numeric_limits<Rva>::max() ? mapped_byte(rva + 1) : std::nullopt;
        return first && second ? std::optional<std::uint16_t>(static_cast<std::uint16_t>(*first) |
                                                              (static_cast<std::uint16_t>(*second) << 8U))
                               : std::nullopt;
    }

    /// Reads a little-endian integer from mapped image bytes.
    /// @param rva First mapped byte of the four-byte field.
    /// @return Decoded little-endian value only when all four non-overflowing RVAs are mapped.
    [[nodiscard]] std::optional<std::uint32_t> mapped_u32(Rva rva) const {
        std::uint32_t value = 0;
        for (std::uint32_t index = 0; index < 4; ++index) {
            if (rva > std::numeric_limits<Rva>::max() - index) {
                return std::nullopt;
            }
            auto byte = mapped_byte(rva + index);
            if (!byte) {
                return std::nullopt;
            }
            value |= static_cast<std::uint32_t>(*byte) << (index * 8U);
        }
        return value;
    }

    /// Reads a little-endian integer from mapped image bytes.
    /// @param rva First mapped byte of the eight-byte field.
    /// @return Decoded little-endian value only when all eight non-overflowing RVAs are mapped.
    [[nodiscard]] std::optional<std::uint64_t> mapped_u64(Rva rva) const {
        std::uint64_t value = 0;
        for (std::uint32_t index = 0; index < 8; ++index) {
            if (rva > std::numeric_limits<Rva>::max() - index) {
                return std::nullopt;
            }
            auto byte = mapped_byte(rva + index);
            if (!byte) {
                return std::nullopt;
            }
            value |= static_cast<std::uint64_t>(*byte) << (index * 8U);
        }
        return value;
    }

    /// Reads a null-terminated mapped string with a bounded scan.
    /// @param rva In-image start of the string.
    /// @param maximum Maximum bytes to inspect; callers derive this from the enclosing record or a parser limit.
    /// @param what Field label included in overflow, gap, and unterminated-string diagnostics.
    /// @return Bytes before the first NUL, or a categorized error when the bound is invalid or no terminator is found.
    [[nodiscard]] std::expected<std::string, ParseError> mapped_string(Rva rva, std::uint64_t maximum,
                                                                       std::string_view what) const {
        std::string result;
        for (std::uint64_t index = 0; index < maximum; ++index) {
            if (rva > std::numeric_limits<Rva>::max() - index) {
                return parse_failure<std::string>(ParseErrorCode::invalid_directory, rva,
                                                  std::string("Overflow while reading ") + std::string(what));
            }
            auto byte = mapped_byte(rva + static_cast<Rva>(index));
            if (!byte) {
                return parse_failure<std::string>(ParseErrorCode::invalid_directory, rva,
                                                  std::string("Unmapped ") + std::string(what));
            }
            if (*byte == 0) {
                return result;
            }
            result.push_back(static_cast<char>(*byte));
        }
        return parse_failure<std::string>(ParseErrorCode::truncated, rva,
                                          std::string("Unterminated ") + std::string(what));
    }

    /// Gets a directory by index when the optional header declares it.
    /// @param index Standard slot requested by a directory parser.
    /// @return Pointer to the owned slot when its index was declared, otherwise null; the pointer is borrowed from
    /// storage.
    [[nodiscard]] const DataDirectory* directory(DirectoryIndex index) const noexcept {
        const auto numeric = static_cast<std::size_t>(index);
        return numeric < storage_.directories.size() ? &storage_.directories[numeric] : nullptr;
    }

    /// Records a tolerated parsing error and marks the result as partial.
    /// @param error Recoverable failure retained for the caller's diagnostics.
    /// @post Sets partial status and transfers the diagnostic into owned storage.
    void record_partial(ParseError error) {
        storage_.parse_status = ParseStatus::partial;
        storage_.parse_diagnostics.push_back(std::move(error));
    }

    /// Borrowing byte reader; its source span remains alive for the synchronous duration of `run`.
    Reader reader_;
    /// Per-load option copy, keeping strictness and limits stable throughout every parsing stage.
    LoadOptions options_;
    /// Public load route captured so direct parser use stays distinct from service conversion work.
    std::string route_;
    /// Optional large-file mapping owner transferred into public image storage on successful parse.
    std::shared_ptr<const detail::MappedFile> mapped_source_;
    /// Local filename attached only by the file-loading entry point.
    std::filesystem::path source_path_;
    /// Mutable aggregate populated in validation order and moved into the public image only on success.
    LoadedPeImage::Storage storage_;
    /// File offset of the validated NT signature, reused as the upper bound for DOS-stub metadata searches.
    FileOffset nt_offset_{};
    /// Recursive resource-directory nodes reached before the parse result, excluding repeated cycle entries.
    std::size_t resource_node_count_{};
    /// Number of named identifiers decoded from resource directory entries.
    std::size_t resource_named_identifier_count_{};
    /// Number of numeric identifiers decoded from resource directory entries.
    std::size_t resource_numeric_identifier_count_{};
    /// Number of resource branches stopped by the configured depth limit.
    std::size_t resource_depth_rejection_count_{};
    /// Number of resource branches stopped because a directory node repeated on the active traversal path.
    std::size_t resource_cycle_rejection_count_{};
    /// Maximum one-based tree depth reached during the latest resource traversal.
    std::size_t resource_maximum_depth_{};
    /// Sum of declared payload sizes for validated resource leaves in the latest traversal.
    std::uint64_t resource_payload_bytes_{};
    /// Whether the latest TLS callback-array scan reached its required null terminator.
    bool tls_callback_terminated_{};
    /// Whether the COFF string-table header and declared extent passed validation.
    bool coff_string_table_present_{};
};

} // namespace

/// Provides public loading entry points that return one owning, validated image or a categorized parse failure.
/// The implementation keeps file I/O separate from the common parser pipeline so span-based callers and file-based
/// callers receive the same PE semantics and resource limits.
export class PeLoader {
public:
    /// Reads the PE preferred image base without mapping or materializing the complete executable.
    /// @param path PE file whose headers should be inspected.
    /// @return The preferred image base stored in the PE32 or PE32+ optional header.
    /// Failure: Returns a categorized I/O, truncation, or header-validation error; reads at most 120 bytes after
    /// bounded seeks, and rejects an NT-header offset beyond the first 16 MiB.
    [[nodiscard]] static std::expected<std::uint64_t, ParseError>
    read_preferred_image_base_file(const std::filesystem::path& path) {
        constexpr std::uint32_t maximum_nt_header_offset{16U * 1024U * 1024U};
        std::ifstream input{path, std::ios::binary};
        if (!input)
            return std::unexpected(ParseError{ParseErrorCode::io_failure, 0, "Unable to open PE header file"});

        const auto read_exact = [&](auto& bytes, FileOffset offset) -> bool {
            input.clear();
            input.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
            if (!input)
                return false;
            input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            return input.gcount() == static_cast<std::streamsize>(bytes.size());
        };
        const auto u16 = [](const auto& bytes, std::size_t offset) {
            return static_cast<std::uint16_t>(bytes[offset]) |
                   static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
        };
        const auto u32 = [](const auto& bytes, std::size_t offset) {
            std::uint32_t value{};
            for (std::size_t index{}; index < sizeof(value); ++index)
                value |= static_cast<std::uint32_t>(bytes[offset + index]) << (index * 8U);
            return value;
        };
        const auto u64 = [](const auto& bytes, std::size_t offset) {
            std::uint64_t value{};
            for (std::size_t index{}; index < sizeof(value); ++index)
                value |= static_cast<std::uint64_t>(bytes[offset + index]) << (index * 8U);
            return value;
        };

        std::array<std::uint8_t, 64> dos_header{};
        if (!read_exact(dos_header, 0U))
            return std::unexpected(ParseError{ParseErrorCode::truncated, 0U, "PE DOS header is truncated"});
        if (dos_header[0] != 'M' || dos_header[1] != 'Z')
            return std::unexpected(ParseError{ParseErrorCode::invalid_dos_signature, 0U,
                                              "PE DOS header has an invalid signature"});
        const auto nt_offset = u32(dos_header, 0x3cU);
        if (nt_offset < dos_header.size() || nt_offset > maximum_nt_header_offset)
            return std::unexpected(ParseError{ParseErrorCode::invalid_dos_offset, 0x3cU,
                                              "PE NT-header offset is outside the bounded header range"});

        std::array<std::uint8_t, 24> nt_and_file_header{};
        if (!read_exact(nt_and_file_header, nt_offset))
            return std::unexpected(ParseError{ParseErrorCode::truncated, nt_offset,
                                              "PE signature or COFF header is truncated"});
        if (nt_and_file_header[0] != 'P' || nt_and_file_header[1] != 'E' || nt_and_file_header[2] != 0U ||
            nt_and_file_header[3] != 0U)
            return std::unexpected(ParseError{ParseErrorCode::invalid_pe_signature, nt_offset,
                                              "PE NT header has an invalid signature"});
        const auto optional_header_size = u16(nt_and_file_header, 20U);
        if (optional_header_size < 32U)
            return std::unexpected(ParseError{ParseErrorCode::invalid_optional_header,
                                              static_cast<FileOffset>(nt_offset) + 24U,
                                              "PE optional header is too short to contain ImageBase"});

        std::array<std::uint8_t, 32> optional_header_prefix{};
        const auto optional_header_offset = static_cast<FileOffset>(nt_offset) + nt_and_file_header.size();
        if (!read_exact(optional_header_prefix, optional_header_offset))
            return std::unexpected(ParseError{ParseErrorCode::truncated, optional_header_offset,
                                              "PE optional header is truncated"});
        const auto magic = u16(optional_header_prefix, 0U);
        if (magic == 0x10bU)
            return static_cast<std::uint64_t>(u32(optional_header_prefix, 28U));
        if (magic == 0x20bU)
            return u64(optional_header_prefix, 24U);
        return std::unexpected(ParseError{ParseErrorCode::invalid_optional_header, optional_header_offset,
                                          "PE optional header magic is unsupported"});
    }

    /// Validates and parses a PE byte span without retaining the caller's storage.
    /// @param bytes Complete immutable PE file bytes; the parser copies them before returning a successful image.
    /// @param options Strictness, directory selection, and allocation/traversal limits for this load.
    /// @return Owning image on success; no result retains a view into `bytes`.
    /// Failure: Returns the first fatal parse/allocation error with a stable category and source offset.
    [[nodiscard]] static std::expected<LoadedPeImage, ParseError> load(std::span<const Byte> bytes,
                                                                       const LoadOptions& options = {}) {
        telemetry::Span load_span{"pe_loader.load_bytes", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "pe_loader"};
        load_span.attribute("recode.pe.parse.route", "bytes");
        load_span.attribute("recode.pe.parse.input_file_size", static_cast<std::int64_t>(bytes.size()));
        try {
            auto parsed = Parser(bytes, options, "bytes").run();
            if (!parsed) {
                record_parse_error(load_span, parsed.error(), "parse",
                                   parsed.error().code == ParseErrorCode::invalid_certificate ? "file_offset" : "rva");
                load_span.fail("PE parser rejected the byte input");
                load_span.result(parsed.error().code == ParseErrorCode::limit_exceeded ? "limit_exceeded" : "error");
                return std::unexpected(parsed.error());
            }
            load_span.attribute("recode.pe.parse.mapped_image_size", static_cast<std::int64_t>(parsed->image_size()));
            load_span.attribute("recode.pe.parse.retained_diagnostic_count",
                                static_cast<std::int64_t>(parsed->parse_diagnostics().size()));
            load_span.result(parsed->is_partial() ? "partial" : "complete");
            return parsed;
        } catch (const std::bad_alloc&) {
            ParseError error{ParseErrorCode::limit_exceeded, 0, "PE parsing exceeded available memory"};
            record_parse_error(load_span, error, "allocation", "file_offset");
            load_span.fail("PE parsing exceeded available memory");
            load_span.result("limit_exceeded");
            telemetry::log(telemetry::Severity::error, "pe_loader", "PE parsing exceeded available memory",
                           std::array{telemetry::Field{"recode.pe.parse.error_code", std::string{"limit_exceeded"}},
                                      telemetry::Field{"recode.pe.parse.error_stage", std::string{"allocation"}}});
            return std::unexpected(std::move(error));
        }
    }

    /// Reads or maps a file and parses it using the same checked loader pipeline.
    /// @param path Filesystem path to the PE input; large-file mappings retain a read-only source handle for the image lifetime.
    /// @param options Strictness and parser resource limits applied after the file has been read.
    /// @return Owning parsed image when file access and parsing succeed. Files of 16 MiB or more use a read-only mapping.
    /// Failure: Returns `io_failure` for open/size/read errors, a limit error for unrepresentable allocation, or a
    /// parse error.
    [[nodiscard]] static std::expected<LoadedPeImage, ParseError> load_file(const std::filesystem::path& path,
                                                                            const LoadOptions& options = {}) {
        telemetry::Span file_span{"pe_loader.file_read", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "pe_loader"};
        file_span.attribute("recode.pe.parse.route", "file");
        file_span.attribute("recode.pe.parse.strict", options.strict);
        file_span.attribute("recode.pe.parse.parse_directories", options.parse_directories);
        file_span.attribute("recode.pe.parse.parse_rich_header", options.parse_rich_header);
        file_span.attribute("recode.pe.parse.maximum_image_size", static_cast<std::int64_t>(options.maximum_image_size));
        file_span.attribute("recode.pe.parse.maximum_directory_entries",
                            static_cast<std::int64_t>(options.maximum_directory_entries));
        file_span.attribute("recode.pe.parse.maximum_resource_depth",
                            static_cast<std::int64_t>(options.maximum_resource_depth));
        const auto fail_file_stage = [&](ParseError error, std::string_view stage)
            -> std::expected<LoadedPeImage, ParseError> {
            record_parse_error(file_span, error, stage, "file_offset");
            file_span.fail("PE file read failed");
            file_span.result(error.code == ParseErrorCode::limit_exceeded ? "limit_exceeded" : "error");
            telemetry::log(telemetry::Severity::error, "pe_loader", "PE file could not be loaded",
                           std::array{telemetry::Field{"recode.pe.parse.error_code",
                                                       std::string{parse_error_code_name(error.code)}},
                                      telemetry::Field{"recode.pe.parse.error_stage", std::string{stage}},
                                      telemetry::Field{"recode.pe.parse.offset_kind", std::string{"file_offset"}},
                                      telemetry::Field{"recode.pe.parse.error_offset_hex",
                                                       parse_offset_hex(error.offset)}});
            return std::unexpected(std::move(error));
        };

        telemetry::Span open_span{"pe_loader.file_read.open", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "pe_loader"};
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        if (!input) {
            ParseError error{ParseErrorCode::io_failure, 0, "Unable to open PE file: " + path.string()};
            record_parse_error(open_span, error, "open", "file_offset");
            open_span.fail("PE file could not be opened");
            open_span.result("io_failure");
            return fail_file_stage(std::move(error), "open");
        }
        open_span.result("ok");
        telemetry::Span size_span{"pe_loader.file_read.size", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "pe_loader"};
        const auto end = input.tellg();
        if (end < 0) {
            ParseError error{ParseErrorCode::io_failure, 0, "Unable to determine PE file size: " + path.string()};
            record_parse_error(size_span, error, "size", "file_offset");
            size_span.fail("PE file size could not be queried");
            size_span.result("io_failure");
            return fail_file_stage(std::move(error), "size");
        }
        const auto size = static_cast<std::uint64_t>(end);
        size_span.attribute("recode.pe.parse.input_file_size", static_cast<std::int64_t>(size));
        size_span.result("ok");
        file_span.attribute("recode.pe.parse.input_file_size", static_cast<std::int64_t>(size));
        if (size > std::numeric_limits<std::size_t>::max()) {
            return fail_file_stage(ParseError{ParseErrorCode::limit_exceeded, 0,
                                              "PE file is too large for this process"}, "size");
        }
        // Keep large source files in the OS page cache so parsing does not allocate a second full-file byte vector.
        constexpr std::uint64_t mapped_file_threshold{16U * 1024U * 1024U};
        if (size >= mapped_file_threshold) {
            telemetry::Span mapping_span{"pe_loader.file_read.mapping", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "pe_loader"};
            mapping_span.attribute("recode.pe.parse.input_file_size", static_cast<std::int64_t>(size));
            auto mapping = detail::MappedFile::open(path);
            if (!mapping) {
                mapping_span.fail(mapping.error().message);
                return fail_file_stage(mapping.error(), "mapping");
            }
            if ((*mapping)->bytes().size() != static_cast<std::size_t>(size)) {
                ParseError error{ParseErrorCode::io_failure, 0,
                                 "PE input changed size while the file mapping was opened"};
                mapping_span.fail(error.message);
                return fail_file_stage(std::move(error), "mapping_size_check");
            }
            mapping_span.result("mapped");
            file_span.attribute("recode.pe.parse.route", "mapped_file");
            file_span.attribute("recode.pe.parse.mapped_source_bytes", static_cast<std::int64_t>(size));
            try {
                auto parsed = Parser((*mapping)->bytes(), options, "mapped_file", *mapping, path).run();
                if (!parsed) {
                    record_parse_error(file_span, parsed.error(), "parse",
                                       parsed.error().code == ParseErrorCode::invalid_certificate ? "file_offset" : "rva");
                    file_span.fail("PE parser rejected the mapped file input");
                    file_span.result(parsed.error().code == ParseErrorCode::limit_exceeded ? "limit_exceeded" : "error");
                    return std::unexpected(parsed.error());
                }
                file_span.attribute("recode.pe.parse.mapped_image_size",
                                    static_cast<std::int64_t>(parsed->image_size()));
                file_span.attribute("recode.pe.parse.retained_diagnostic_count",
                                    static_cast<std::int64_t>(parsed->parse_diagnostics().size()));
                file_span.result(parsed->is_partial() ? "partial" : "complete");
                return parsed;
            } catch (const std::bad_alloc&) {
                return fail_file_stage(ParseError{ParseErrorCode::limit_exceeded, 0,
                                                  "PE parsing exceeded available memory"}, "mapped_parse");
            }
        }
        std::vector<Byte> bytes;
        telemetry::Span allocation_span{"pe_loader.file_read.allocation", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "pe_loader"};
        allocation_span.attribute("recode.pe.parse.input_file_size", static_cast<std::int64_t>(size));
        try {
            bytes.resize(static_cast<std::size_t>(size));
        } catch (const std::bad_alloc&) {
            ParseError error{ParseErrorCode::limit_exceeded, 0, "PE file is too large to retain in memory"};
            record_parse_error(allocation_span, error, "allocation", "file_offset");
            allocation_span.fail("PE input buffer allocation failed");
            allocation_span.result("limit_exceeded");
            return fail_file_stage(std::move(error), "allocation");
        }
        allocation_span.result("ok");
        input.seekg(0);
        telemetry::Span read_span{"pe_loader.file_read.read", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "pe_loader"};
        read_span.attribute("recode.pe.parse.requested_bytes", static_cast<std::int64_t>(size));
        std::size_t bytes_read = 0;
        if (!bytes.empty()) {
            input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            bytes_read = static_cast<std::size_t>(std::max<std::streamsize>(input.gcount(), 0));
            read_span.attribute("recode.pe.parse.read_bytes", static_cast<std::int64_t>(bytes_read));
            if (!input) {
                ParseError error{ParseErrorCode::io_failure, static_cast<FileOffset>(bytes_read),
                                 "Unable to read PE file: " + path.string()};
                record_parse_error(read_span, error, "read", "file_offset");
                read_span.fail("PE file read was incomplete");
                read_span.result("io_failure");
                return fail_file_stage(std::move(error), "read");
            }
        }
        read_span.attribute("recode.pe.parse.read_bytes", static_cast<std::int64_t>(bytes_read));
        read_span.result("ok");
        try {
            auto parsed = Parser(bytes, options, "file", {}, path).run();
            if (!parsed) {
                record_parse_error(file_span, parsed.error(), "parse",
                                   parsed.error().code == ParseErrorCode::invalid_certificate ? "file_offset" : "rva");
                file_span.fail("PE parser rejected the file input");
                file_span.result(parsed.error().code == ParseErrorCode::limit_exceeded ? "limit_exceeded" : "error");
                return std::unexpected(parsed.error());
            }
            file_span.attribute("recode.pe.parse.mapped_image_size", static_cast<std::int64_t>(parsed->image_size()));
            file_span.attribute("recode.pe.parse.retained_diagnostic_count",
                                static_cast<std::int64_t>(parsed->parse_diagnostics().size()));
            file_span.result(parsed->is_partial() ? "partial" : "complete");
            return parsed;
        } catch (const std::bad_alloc&) {
            return fail_file_stage(ParseError{ParseErrorCode::limit_exceeded, 0,
                                              "PE parsing exceeded available memory"}, "parse");
        }
    }
};

/// Returns the conventional architecture name for a PE machine value.
/// @param machine Recognized machine enum; unknown and extension values share a stable fallback label.
/// @return Static-lifetime display text; no allocation or parsing state is involved.
std::string_view machine_name(Machine machine) noexcept {
    switch (machine) {
        case Machine::i386:
            return "i386";
        case Machine::amd64:
            return "AMD64 / x86-64";
        case Machine::arm:
            return "ARM";
        case Machine::armnt:
            return "ARMNT";
        case Machine::thumb:
            return "Thumb";
        case Machine::arm64:
            return "ARM64";
        case Machine::arm64ec:
            return "ARM64EC";
        case Machine::arm64x:
            return "ARM64X";
        case Machine::ia64:
            return "IA64";
        case Machine::mips16:
            return "MIPS16";
        case Machine::mipsfpu:
            return "MIPS FPU";
        case Machine::mipsfpu16:
            return "MIPS FPU16";
        case Machine::powerpc:
            return "PowerPC";
        case Machine::powerpcfp:
            return "PowerPC FP";
        case Machine::sh3:
            return "SuperH3";
        case Machine::sh4:
            return "SuperH4";
        case Machine::ebc:
            return "EBC";
        case Machine::riscv32:
            return "RISC-V 32";
        case Machine::riscv64:
            return "RISC-V 64";
        case Machine::riscv128:
            return "RISC-V 128";
        case Machine::loongarch32:
            return "LoongArch 32";
        case Machine::loongarch64:
            return "LoongArch 64";
        default:
            return "Unknown";
    }
}

/// Returns the Windows symbolic name for a directory index.
/// @param index Standard directory index whose Windows spelling is requested.
/// @return Static-lifetime `IMAGE_DIRECTORY_ENTRY_*` text, or `RESERVED` for unrecognized values.
std::string_view directory_name(DirectoryIndex index) noexcept {
    switch (index) {
        case DirectoryIndex::export_table:
            return "IMAGE_DIRECTORY_ENTRY_EXPORT";
        case DirectoryIndex::import_table:
            return "IMAGE_DIRECTORY_ENTRY_IMPORT";
        case DirectoryIndex::resource_table:
            return "IMAGE_DIRECTORY_ENTRY_RESOURCE";
        case DirectoryIndex::exception_table:
            return "IMAGE_DIRECTORY_ENTRY_EXCEPTION";
        case DirectoryIndex::security:
            return "IMAGE_DIRECTORY_ENTRY_SECURITY";
        case DirectoryIndex::base_relocation_table:
            return "IMAGE_DIRECTORY_ENTRY_BASERELOC";
        case DirectoryIndex::debug:
            return "IMAGE_DIRECTORY_ENTRY_DEBUG";
        case DirectoryIndex::architecture:
            return "IMAGE_DIRECTORY_ENTRY_ARCHITECTURE";
        case DirectoryIndex::global_pointer:
            return "IMAGE_DIRECTORY_ENTRY_GLOBALPTR";
        case DirectoryIndex::tls_table:
            return "IMAGE_DIRECTORY_ENTRY_TLS";
        case DirectoryIndex::load_config:
            return "IMAGE_DIRECTORY_ENTRY_LOAD_CONFIG";
        case DirectoryIndex::bound_import:
            return "IMAGE_DIRECTORY_ENTRY_BOUND_IMPORT";
        case DirectoryIndex::import_address_table:
            return "IMAGE_DIRECTORY_ENTRY_IAT";
        case DirectoryIndex::delay_import:
            return "IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT";
        case DirectoryIndex::clr_runtime_header:
            return "IMAGE_DIRECTORY_ENTRY_COM_DESCRIPTOR";
        default:
            return "RESERVED";
    }
}

} // namespace pe
