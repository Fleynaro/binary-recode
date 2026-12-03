// Module purpose: This module exposes the Sleigh decode boundary using canonical ReCode core values while hiding the
// legacy parser's shared mutable runtime. Its content identity lets callers bind semantic work to the exact compiled
// specification selected for that runtime, independent of a machine-local file path.
// The standard library is imported through the C++23 module interface so this
// public API does not depend on textual standard-header inclusion.
export module sleigh_runtime;
import std;
export import recode.core;

export namespace sleigh_runtime {

/// Re-exports the canonical decoder value vocabulary without defining runtime-local DTOs.
using OperandKind = recode::core::OperandKind;
using Operand = recode::core::DecodedOperand;
using Varnode = recode::core::StorageLocation;
using PcodeOpcode = recode::core::PcodeOpcode;
using PcodeOp = recode::core::PcodeOp;
using FlowKind = recode::core::FlowKind;
using FlowInfo = recode::core::DecodedFlowInfo;
using ProcessorContext = recode::core::ProcessorContext;
/// Preserves the pair-based context fixture spelling without defining a runtime DTO.
using ContextValue = std::pair<std::string, std::uint64_t>;
using Instruction = recode::core::DecodedInstruction;
using DecodeError = recode::core::DecodeError;

/// Selects whether a decoder shares immutable language tables with peers or owns its mutable translator state.
enum class DecoderRuntimeSharing {
    /// Uses the process-wide specification cache and mutex; this keeps normal single-request decoders memory efficient.
    shared,
    /// Loads an independent translator runtime so CPU-bound decodes can proceed without a global translator lock.
    isolated,
};

/// Compatibility spelling retained by analyzer workers that predate the storage decoder API.
using RuntimeSharingPolicy = DecoderRuntimeSharing;

/// Carries only byte-level instruction identity for hash scans that do not need operands or p-code.
struct InstructionShape final {
    /// Address at which the shaped instruction begins.
    std::uint64_t address{};
    /// Number of bytes occupied by the instruction.
    std::size_t length{};
    /// Exact instruction bytes copied from the caller's bounded input window.
    std::vector<std::uint8_t> bytes;
    /// Bit mask selecting constructor-fixed bytes, matching full decode metadata.
    std::vector<std::uint8_t> instruction_mask;
};

/// Carries only the instruction boundary and control-flow facts needed by temporary code proofs.
struct InstructionFlow final {
    /// Address at which the instruction begins.
    std::uint64_t address{};
    /// Number of bytes occupied by the instruction.
    std::size_t length{};
    /// Derived control-flow kind and optional destination.
    FlowInfo flow;
};

/// Owns a compiled SLA runtime and decodes bounded instruction windows.
class Decoder final {
public:
    /// Loads and validates the specified binary SLA file with the requested translator-sharing policy.
    ///
    /// Throws `std::runtime_error` when the file cannot be opened or has an
    /// unsupported SLA format version.
    /// @param sla_path Compiled language specification path or filename resolved by this module.
    /// @param runtime_sharing Shared mode reuses cached tables; isolated mode owns an independent mutable translator.
    explicit Decoder(std::filesystem::path sla_path,
                     DecoderRuntimeSharing runtime_sharing = DecoderRuntimeSharing::shared);

    /// Releases all compiled SLA state and owned runtime resources.
    ~Decoder();

    /// Prevents copying an owning compiled runtime.
    Decoder(const Decoder&) = delete;

    /// Prevents copying an owning compiled runtime.
    Decoder& operator=(const Decoder&) = delete;

    /// Transfers compiled runtime ownership without reloading the SLA file.
    Decoder(Decoder&&) noexcept;

    /// Releases the current runtime and transfers compiled runtime ownership.
    Decoder& operator=(Decoder&&) noexcept;

    /// Decodes bytes at `address`, resolves operands, and materializes all p-code.
    ///
    /// At most the architectural Sleigh instruction buffer (16 bytes) is
    /// accepted. Extra bytes are rejected instead of being silently truncated.
    [[nodiscard]] std::expected<Instruction, DecodeError>
    decode(std::uint64_t address, std::span<const std::uint8_t> bytes, const ProcessorContext& context = {});

    /// Decodes the byte shape and fixed-bit mask without emitting p-code or materializing operands.
    /// @param address Preferred address of the instruction.
    /// @param bytes Bounded byte window supplied by the caller; at most 16 bytes are accepted.
    /// @param context Processor context values used to select the same constructor as full decode.
    /// @return Exact instruction identity fields, or a checked decode error.
    [[nodiscard]] std::expected<InstructionShape, DecodeError>
    decode_shape(std::uint64_t address, std::span<const std::uint8_t> bytes,
                 const ProcessorContext& context = {});

    /// Decodes instruction length and flow without formatting assembly or materializing full p-code operands.
    [[nodiscard]] std::expected<InstructionFlow, DecodeError>
    decode_flow(std::uint64_t address, std::span<const std::uint8_t> bytes,
                const ProcessorContext& context = {});

    /// Returns the loaded language's user-defined p-code operation names in their stable SLA index order.
    /// @return Names indexed by the numeric CALLOTHER selector, with empty entries preserved when present.
    [[nodiscard]] std::vector<std::string> user_operation_names() const;

    /// Returns the processor register name for one exact storage range, or an empty string.
    [[nodiscard]] std::string register_name(std::string_view space_name, std::uint64_t offset, std::uint32_t size);

    /// Resolves one named processor register to exact byte-addressed storage, or returns no value when it is absent.
    /// @param name Processor register name as declared by the loaded SLA.
    /// @return Exact register address-space/offset/size storage, or no value for an unsupported name.
    [[nodiscard]] std::optional<Varnode> register_storage(std::string_view name);

    /// Returns the exact compiled SLA identity selected for this decoder's loaded runtime.
    /// @return Versioned SHA-256 fingerprint of the binary specification bytes, independent of filesystem path.
    [[nodiscard]] std::string specification_fingerprint() const;

private:
    class Implementation;
    std::unique_ptr<Implementation> implementation_;
};

/// Returns the source-tree directory containing the module's compiled SLA specifications.
///
/// The directory is supplied by the module build and is shared by library users and
/// command-line frontends. Callers may still provide an explicit relative or absolute path.
[[nodiscard]] std::filesystem::path default_specification_directory();

/// Resolves a specification name while preserving explicitly qualified paths.
///
/// A path containing only a filename is resolved below `default_specification_directory()`;
/// paths with a parent component are returned unchanged. The function does not require the
/// resulting file to exist and therefore can be used for diagnostics before loading.
[[nodiscard]] std::filesystem::path resolve_sla_path(std::filesystem::path sla_path);

/// Returns the canonical textual name of a materialized p-code opcode.
[[nodiscard]] std::string_view opcode_name(PcodeOpcode opcode);

} // namespace sleigh_runtime
