// Module purpose: This module declares application commands and their execution results. It keeps shared callers
// independent of runtime infrastructure so implementations can be composed or replaced without changing the core
// interface.
export module recode.core.contracts.command;

import std;
import recode.core.data_object;
import recode.core.binary;
import recode.core.decompilation;
import recode.core.events.event;
import recode.core.events.code;
import recode.core.function;
import recode.core.function_id;
import recode.core.flow;
import recode.core.identifiers;
import recode.core.instruction;
import recode.core.reference;
import recode.core.function_signature;
import recode.core.symbol;
import recode.core.variable;
import recode.core.contracts.pe_loader;
import recode.core.contracts.pcode_decoder;

export namespace recode::core::contracts {

/// Requests creation of a project session from one primary artifact.
struct CreateProject {
    /// Project identity that scopes this value or operation.
    ProjectId project;
    /// Filesystem directory that owns this project's durable data.
    std::filesystem::path directory;
    /// Binary artifact carried by this request or result.
    BinaryArtifact artifact;
};

/// Requests loading and materialization of the primary binary.
struct LoadPrimaryBinary {
    /// Binary artifact carried by this request or result.
    BinaryArtifact artifact;
    /// Configuration choices that control this operation.
    LoadOptions options;
};

/// Requests one transient decoder response.
struct DecodeInstruction {
    /// Request data supplied to the operation.
    DecodeRequest request;
    /// Whether the decoded instruction should be stored in the project model.
    bool materialize{};
};

/// Requests a bounded decoder batch.
struct DecodeInstructionBatch {
    /// Request data supplied to the operation.
    DecodeBatchRequest request;
    /// Whether decoded instructions should be stored in the project model.
    bool materialize{};
};

/// Requests asynchronous function decompilation.
struct DecompileFunction {
    /// Function identity or snapshot to which this value applies.
    FunctionKey function;
};

/// Requests asynchronous Function ID matching.
struct IdentifyFunction {
    /// Function identity or snapshot to which this value applies.
    FunctionKey function;
    /// Configuration choices that control this operation.
    FunctionIdOptions options;
};

/// Starts the project analysis scheduler.
struct StartAnalysis {
    /// Analysis run identity selected for execution.
    std::optional<AnalysisRunId> run;
};

/// Requests a source-priority-aware function rename.
struct RenameFunction {
    /// Function identity or snapshot to which this value applies.
    FunctionKey function;
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Source category that owns the function rename.
    std::string source{"user"};
    /// Optional destination namespace path; a present empty string moves the function to the root namespace.
    std::optional<std::string> namespace_name;
};

/// Requests a complete signature replacement.
struct AssignFunctionSignature {
    /// Function identity or snapshot to which this value applies.
    FunctionKey function;
    /// Function signature applied to the function.
    FunctionSignature signature;
};

/// Replaces the user-authored comment attached to one existing project symbol.
struct AssignSymbolComment {
    /// Stable project identity of the symbol whose comment is updated.
    EntityId symbol;
    /// New comment text; an empty value clears the comment.
    std::string comment;
};

/// Requests a durable rename of one address-backed global symbol.
struct RenameSymbol {
    /// Stable project identity of the global symbol to rename.
    EntityId symbol;
    /// New source spelling for the global symbol.
    std::string name;
    /// Optional destination namespace path; a present empty string moves the symbol to the root namespace.
    std::optional<std::string> namespace_name;
};

/// Requests a data object definition.
struct DefineData {
    /// Data object or payload defined by the command.
    DataObject data;
};

/// Assigns an explicitly committed set of local variables to a function snapshot.
struct AssignFunctionVariables {
    /// Function identity or snapshot whose committed locals are replaced.
    FunctionKey function;
    /// Complete set of user-approved variable names, types, storage, and live ranges.
    std::vector<VariableDescription> variables;
};

/// Removes one current typed-data candidate while retaining its deletion in event history.
struct RemoveDataObject {
    /// Stable identity of the candidate to remove; overlapping candidates remain independent.
    EntityId data_object;
};

/// Requests creation of a function snapshot.
struct CreateFunction {
    /// Function identity or snapshot to which this value applies.
    FunctionSnapshot function;
};

/// Requests insertion of one reference.
struct AddReference {
    /// Reference value created or updated by the command.
    Reference reference;
};

/// Requests a flow override.
struct SetFlowOverride {
    /// Flow override applied to the selected instruction.
    FlowOverride override_value;
};

/// Requests an address-scoped user instruction edit, candidate alternative, or history-preserving undo/redo.
struct SetInstructionOverride {
    /// Overlay event payload containing candidate scope, edit facts, and optional base-publication precondition.
    events::InstructionOverride override_value;
};

/// Requests orderly project closure.
struct CloseProject {};

/// Enumerates every command accepted by the runtime dispatcher.
using CommandPayload =
    std::variant<CreateProject, LoadPrimaryBinary, DecodeInstruction, DecodeInstructionBatch, DecompileFunction,
                 IdentifyFunction, StartAnalysis, RenameFunction, AssignFunctionSignature, AssignSymbolComment,
                 RenameSymbol, DefineData, AssignFunctionVariables, RemoveDataObject, CreateFunction, AddReference,
                 SetFlowOverride, SetInstructionOverride, CloseProject>;

/// Adds routing and optimistic-concurrency metadata to a command payload.
struct CommandRequest {
    /// Stable identity of the command represented by this value.
    CommandId id;
    /// Project identity that scopes this value or operation.
    ProjectId project;
    /// Correlation identity used to connect the request and its outcome.
    CorrelationId correlation;
    /// Identity of the command or event that caused this request.
    std::optional<CausationId> causation;
    /// Project revision required before the requested state change can commit.
    std::optional<Revision> expected_revision;
    /// Serialized event data needed to rebuild projected state.
    CommandPayload payload;
};

/// Classifies the transient outcome of a command.
enum class CommandStatus : std::uint8_t { completed, queued, cancelled, rejected, failed };

/// Returns the stable source-level command kind without inspecting or serializing its payload.
/// @param payload Typed command variant whose active alternative identifies the requested operation.
/// @return A bounded snake-case name suitable for span attributes and structured logs.
[[nodiscard]] inline std::string_view command_kind_name(const CommandPayload& payload) noexcept {
    return std::visit(
        [](const auto& command) -> std::string_view {
            using Command = std::remove_cvref_t<decltype(command)>;
            if constexpr (std::is_same_v<Command, CreateProject>)
                return "create_project";
            else if constexpr (std::is_same_v<Command, LoadPrimaryBinary>)
                return "load_primary_binary";
            else if constexpr (std::is_same_v<Command, DecodeInstruction>)
                return "decode_instruction";
            else if constexpr (std::is_same_v<Command, DecodeInstructionBatch>)
                return "decode_instruction_batch";
            else if constexpr (std::is_same_v<Command, DecompileFunction>)
                return "decompile_function";
            else if constexpr (std::is_same_v<Command, IdentifyFunction>)
                return "identify_function";
            else if constexpr (std::is_same_v<Command, StartAnalysis>)
                return "start_analysis";
            else if constexpr (std::is_same_v<Command, RenameFunction>)
                return "rename_function";
            else if constexpr (std::is_same_v<Command, AssignFunctionSignature>)
                return "assign_function_signature";
            else if constexpr (std::is_same_v<Command, AssignSymbolComment>)
                return "assign_symbol_comment";
            else if constexpr (std::is_same_v<Command, RenameSymbol>)
                return "rename_symbol";
            else if constexpr (std::is_same_v<Command, DefineData>)
                return "define_data";
            else if constexpr (std::is_same_v<Command, AssignFunctionVariables>)
                return "assign_function_variables";
            else if constexpr (std::is_same_v<Command, RemoveDataObject>)
                return "remove_data_object";
            else if constexpr (std::is_same_v<Command, CreateFunction>)
                return "create_function";
            else if constexpr (std::is_same_v<Command, AddReference>)
                return "add_reference";
            else if constexpr (std::is_same_v<Command, SetFlowOverride>)
                return "set_flow_override";
            else if constexpr (std::is_same_v<Command, SetInstructionOverride>)
                return "set_instruction_override";
            else
                return "close_project";
        },
        payload);
}

/// Returns the stable diagnostic spelling for one typed command response state.
/// @param status Domain-level completion state returned by the command handler.
/// @return A bounded category suitable for span attributes and structured logs.
[[nodiscard]] inline std::string_view command_status_name(CommandStatus status) noexcept {
    switch (status) {
        case CommandStatus::completed:
            return "completed";
        case CommandStatus::queued:
            return "queued";
        case CommandStatus::cancelled:
            return "cancelled";
        case CommandStatus::rejected:
            return "rejected";
        case CommandStatus::failed:
            return "failed";
    }
    return "failed";
}

/// Carries the non-event result of a command.
using CommandResult = std::variant<std::monostate, Revision, Instruction, DataObject, DecodeBatchResult, PeLoadResult,
                                   FunctionSnapshot, Decompilation, FunctionIdResult, std::string>;

/// Returns a command result and the events committed while producing it.
struct CommandResponse {
    /// Identity of the command that produced this response and its committed events.
    CommandId command;
    /// Current lifecycle or completion state.
    CommandStatus status{CommandStatus::failed};
    /// Value produced by the operation.
    std::optional<CommandResult> result;
    /// Event identities appended while handling the command.
    std::vector<EventId> appended_events;
    /// Project revision produced by the successful commit.
    std::optional<Revision> committed_revision;
    /// Warnings and errors produced by this operation.
    std::vector<Diagnostic> diagnostics;
};

/// Handles typed command execution in a runtime-owned project commit lane.
class ICommandHandler {
public:
    /// Releases a command handler through its contract.
    virtual ~ICommandHandler() = default;

    /// Validates and executes one command request.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] virtual Result<CommandResponse> handle(const CommandRequest& request) = 0;
};

} // namespace recode::core::contracts
