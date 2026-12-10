"""Generated immutable wire DTOs; regenerate from contracts/src/index.ts, do not edit."""
# ruff: noqa
from __future__ import annotations
from typing import Literal
from pydantic import BaseModel, ConfigDict, Field


class WireModel(BaseModel):
    """Base contract model preserving JSON aliases and omission semantics."""
    model_config = ConfigDict(frozen=True, populate_by_name=True, extra='ignore')

class AnalysisCatalogResultItem(WireModel):
    """Typed DTO for the `analysis_catalog_result_item` wire shape."""
    default_enabled: Literal[False, True] = Field(alias='defaultEnabled', description='Wire value `defaultEnabled`.')
    description: str = Field(alias='description', description='Wire value `description`.')
    detail: str = Field(alias='detail', description='Wire value `detail`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    settings: list[AnalysisCatalogResultItemSettingsItem] = Field(alias='settings', description='Wire value `settings`.')

class AnalysisCatalogResultItemSettingsItem(WireModel):
    """Typed DTO for the `analysis_catalog_result_item_settings_item` wire shape."""
    default_value: str | int | bool = Field(alias='defaultValue', description='Wire value `defaultValue`.')
    description: str = Field(alias='description', description='Wire value `description`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: Literal['number', 'checkbox', 'select', 'text'] = Field(alias='kind', description='Wire value `kind`.')
    label: str = Field(alias='label', description='Wire value `label`.')
    options: list[str] | None = Field(default=None, alias='options', description='Wire value `options`.')

class AnalysisStartParams(WireModel):
    """Typed DTO for the `analysis_start_params` wire shape."""
    analyzer_ids: list[str] = Field(alias='analyzerIds', description='Wire value `analyzerIds`.')
    settings: AnalysisStartParamsSettings = Field(alias='settings', description='Wire value `settings`.')

class AnalysisStartParamsSettings(WireModel):
    """Typed DTO for the `analysis_start_params_settings` wire shape."""
    pass

class AnalysisStartParamsSettingsAdditionalValue(WireModel):
    """Typed DTO for the `analysis_start_params_settings_additional_value` wire shape."""
    pass

class AnalysisStartResult(WireModel):
    """Typed DTO for the `analysis_start_result` wire shape."""
    analysis_id: str = Field(alias='analysisId', description='Wire value `analysisId`.')
    events: list[AnalysisStartResultEventsItem] = Field(alias='events', description='Wire value `events`.')
    status: str = Field(alias='status', description='Wire value `status`.')

class AnalysisStartResultEventsItem(WireModel):
    """Typed DTO for the `analysis_start_result_events_item` wire shape."""
    analyzer_id: str = Field(alias='analyzerId', description='Wire value `analyzerId`.')
    message: str = Field(alias='message', description='Wire value `message`.')
    phase: Literal['started', 'progress', 'completed', 'skipped', 'disabled', 'failed'] = Field(alias='phase', description='Wire value `phase`.')

class CfgGetParams(WireModel):
    """Typed DTO for the `cfg_get_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')

class CfgGetResult(WireModel):
    """Typed DTO for the `cfg_get_result` wire shape."""
    blocks: list[CfgGetResultBlocksItem] = Field(alias='blocks', description='Wire value `blocks`.')
    edges: list[CfgGetResultEdgesItem] = Field(alias='edges', description='Wire value `edges`.')
    entry_block_id: str = Field(alias='entryBlockId', description='Wire value `entryBlockId`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    version: int = Field(alias='version', description='Wire value `version`.')

class CfgGetResultBlocksItem(WireModel):
    """Typed DTO for the `cfg_get_result_blocks_item` wire shape."""
    end: str = Field(alias='end', description='Wire value `end`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    instruction_count: int = Field(alias='instructionCount', description='Wire value `instructionCount`.')
    is_entry: Literal[False, True] = Field(alias='isEntry', description='Wire value `isEntry`.')
    start: str = Field(alias='start', description='Wire value `start`.')

class CfgGetResultEdgesItem(WireModel):
    """Typed DTO for the `cfg_get_result_edges_item` wire shape."""
    from_: str = Field(alias='from', description='Wire value `from`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: Literal['unconditional', 'call', 'return', 'conditional-true', 'conditional-false'] = Field(alias='kind', description='Wire value `kind`.')
    label: str | None = Field(default=None, alias='label', description='Wire value `label`.')
    to: str = Field(alias='to', description='Wire value `to`.')

class DebugAttachParams(WireModel):
    """Typed DTO for the `debug_attach_params` wire shape."""
    operation_timeout_ms: int | None = Field(default=None, alias='operationTimeoutMs', description='Wire value `operationTimeoutMs`.')
    process_id: str = Field(alias='processId', description='Wire value `processId`.')
    runtime_patch_path: str | None = Field(default=None, alias='runtimePatchPath', description='Optional native runtime library to load into the attached target.')
    stop_on_first_chance_exceptions: Literal[False, True] | None = Field(default=None, alias='stopOnFirstChanceExceptions', description='Wire value `stopOnFirstChanceExceptions`.')
    target_description: str | None = Field(default=None, alias='targetDescription', description='Wire value `targetDescription`.')

class DebugCapabilitiesParams(WireModel):
    """Typed DTO for the `debug_capabilities_params` wire shape."""
    pass

class DebugCapabilitiesResult(WireModel):
    """Typed DTO for the `debug_capabilities_result` wire shape."""
    live_available: Literal[False, True] = Field(alias='liveAvailable', description='Wire value `liveAvailable`.')
    live_diagnostic: str = Field(alias='liveDiagnostic', description='Wire value `liveDiagnostic`.')
    maximum_memory_read: int = Field(alias='maximumMemoryRead', description='Wire value `maximumMemoryRead`.')
    session_limit: int = Field(alias='sessionLimit', description='Wire value `sessionLimit`.')
    trace_available: Literal[False, True] = Field(alias='traceAvailable', description='Wire value `traceAvailable`.')
    trace_diagnostic: str = Field(alias='traceDiagnostic', description='Wire value `traceDiagnostic`.')

class DebugLaunchParams(WireModel):
    """Typed DTO for the `debug_launch_params` wire shape."""
    arguments: list[str] | None = Field(default=None, alias='arguments', description='Wire value `arguments`.')
    environment: DebugLaunchParamsEnvironment | None = Field(default=None, alias='environment', description='Wire value `environment`.')
    inherit_environment: Literal[False, True] | None = Field(default=None, alias='inheritEnvironment', description='Wire value `inheritEnvironment`.')
    operation_timeout_ms: int | None = Field(default=None, alias='operationTimeoutMs', description='Wire value `operationTimeoutMs`.')
    program: str = Field(alias='program', description='Wire value `program`.')
    runtime_patch_path: str | None = Field(default=None, alias='runtimePatchPath', description='Optional native runtime library to load before the launched target resumes.')
    stop_on_first_chance_exceptions: Literal[False, True] | None = Field(default=None, alias='stopOnFirstChanceExceptions', description='Wire value `stopOnFirstChanceExceptions`.')
    target_description: str | None = Field(default=None, alias='targetDescription', description='Wire value `targetDescription`.')
    working_directory: str | None = Field(default=None, alias='workingDirectory', description='Wire value `workingDirectory`.')

class DebugLaunchParamsEnvironment(WireModel):
    """Typed DTO for the `debug_launch_params_environment` wire shape."""
    pass

class DebugLaunchResult(WireModel):
    """Typed DTO for the `debug_launch_result` wire shape."""
    process: DebugProcessesResultItem = Field(alias='process', description='Wire value `process`.')
    runtime_library: DebugLaunchResultRuntimeLibrary | None = Field(default=None, alias='runtimeLibrary', description='Optional result returned when launch/attach requested an opt-in runtime library.')
    session: DebugSessionsResultItem = Field(alias='session', description='Wire value `session`.')

class DebugLaunchResultRuntimeLibrary(WireModel):
    """Typed DTO for the `debug_launch_result_runtime_library` wire shape."""
    already_loaded: Literal[False, True] = Field(alias='alreadyLoaded', description='Wire value `alreadyLoaded`.')
    initialized: Literal[False, True] = Field(alias='initialized', description='Wire value `initialized`.')
    initializer_status: int | None = Field(default=None, alias='initializerStatus', description='Wire value `initializerStatus`.')
    module_base: str = Field(alias='moduleBase', description='Wire value `moduleBase`.')
    process_id: str = Field(alias='processId', description='Wire value `processId`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugPcodeSnapshotLaunchParams(WireModel):
    """Typed DTO for the `debug_pcode_snapshot_launch_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Generated function whose snapshot supplies the initial VM state and captured oracle.')
    snapshot_path: str = Field(alias='snapshotPath', description='Canonical project snapshot path validated against the function identity and schema.')

class DebugProcessesResultItem(WireModel):
    """Typed DTO for the `debug_processes_result_item` wire shape."""
    command_line: str = Field(alias='commandLine', description='Wire value `commandLine`.')
    exit_code: int | None = Field(default=None, alias='exitCode', description='Wire value `exitCode`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    image: str = Field(alias='image', description='Wire value `image`.')
    state: Literal['unknown', 'running', 'created', 'stopped', 'exited', 'detached'] = Field(alias='state', description='Wire value `state`.')
    target_description: str = Field(alias='targetDescription', description='Wire value `targetDescription`.')

class DebugSessionBreakpointEnableParams(WireModel):
    """Typed DTO for the `debug_session_breakpoint_enable_params` wire shape."""
    breakpoint_id: int = Field(alias='breakpointId', description='Wire value `breakpointId`.')
    enabled: Literal[False, True] = Field(alias='enabled', description='Wire value `enabled`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionBreakpointEnableResult(WireModel):
    """Typed DTO for the `debug_session_breakpoint_enable_result` wire shape."""
    breakpoint_id: int = Field(alias='breakpointId', description='Wire value `breakpointId`.')
    enabled: Literal[False, True] = Field(alias='enabled', description='Wire value `enabled`.')

class DebugSessionBreakpointRemoveParams(WireModel):
    """Typed DTO for the `debug_session_breakpoint_remove_params` wire shape."""
    breakpoint_id: int = Field(alias='breakpointId', description='Wire value `breakpointId`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionBreakpointRemoveResult(WireModel):
    """Typed DTO for the `debug_session_breakpoint_remove_result` wire shape."""
    breakpoint_id: int = Field(alias='breakpointId', description='Wire value `breakpointId`.')
    removed: Literal[False, True] = Field(alias='removed', description='Wire value `removed`.')

class DebugSessionBreakpointsParams(WireModel):
    """Typed DTO for the `debug_session_breakpoints_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionBreakpointsResultItem(WireModel):
    """Typed DTO for the `debug_session_breakpoints_result_item` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    enabled: Literal[False, True] = Field(alias='enabled', description='Wire value `enabled`.')
    hit_count: int = Field(alias='hitCount', description='Wire value `hitCount`.')
    id: int = Field(alias='id', description='Wire value `id`.')
    one_shot: Literal[False, True] = Field(alias='oneShot', description='Wire value `oneShot`.')
    owners: list[str] = Field(alias='owners', description='Wire value `owners`.')

class DebugSessionBreakpointsSetParamsVariant2BreakpointsItem(WireModel):
    """Typed DTO for the `debug_session_breakpoints_set_params_variant_2_breakpoints_item` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    one_shot: Literal[False, True] | None = Field(default=None, alias='oneShot', description='Wire value `oneShot`.')

class DebugSessionBreakpointsSetResultItem(WireModel):
    """Typed DTO for the `debug_session_breakpoints_set_result_item` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    group_id: str = Field(alias='groupId', description='Wire value `groupId`.')
    id: int = Field(alias='id', description='Wire value `id`.')
    one_shot: Literal[False, True] | None = Field(default=None, alias='oneShot', description='Wire value `oneShot`.')
    verified: Literal[False, True] = Field(alias='verified', description='Wire value `verified`.')

class DebugSessionCloseParams(WireModel):
    """Typed DTO for the `debug_session_close_params` wire shape."""
    action: Literal['detach', 'terminate', 'close'] | None = Field(default=None, alias='action', description='Wire value `action`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionCloseResult(WireModel):
    """Typed DTO for the `debug_session_close_result` wire shape."""
    action: str | None = Field(default=None, alias='action', description='Wire value `action`.')
    closed: Literal[False, True] | None = Field(default=None, alias='closed', description='Wire value `closed`.')
    enabled: Literal[False, True] | None = Field(default=None, alias='enabled', description='Wire value `enabled`.')
    removed: Literal[False, True] | None = Field(default=None, alias='removed', description='Wire value `removed`.')
    running: Literal[False, True] | None = Field(default=None, alias='running', description='Wire value `running`.')
    selected: Literal[False, True] | None = Field(default=None, alias='selected', description='Wire value `selected`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    thread_id: str | None = Field(default=None, alias='threadId', description='Wire value `threadId`.')
    written_size: int | None = Field(default=None, alias='writtenSize', description='Wire value `writtenSize`.')

class DebugSessionContinueParams(WireModel):
    """Typed DTO for the `debug_session_continue_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionEventsParams(WireModel):
    """Typed DTO for the `debug_session_events_params` wire shape."""
    maximum_events: int | None = Field(default=None, alias='maximumEvents', description='Wire value `maximumEvents`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionEventsResultItemVariant2(WireModel):
    """Typed DTO for the `debug_session_events_result_item_variant_2` wire shape."""
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    result: NotificationsNextResultEventsItemVariant3ParamsVariant1 | NotificationsNextResultEventsItemVariant3ParamsVariant2 = Field(alias='result', description='Wire value `result`.')

class DebugSessionFrameEvaluateParams(WireModel):
    """Typed DTO for the `debug_session_frame_evaluate_params` wire shape."""
    expression: str = Field(alias='expression', description='Wire value `expression`.')
    frame_level: int = Field(alias='frameLevel', description='Wire value `frameLevel`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    thread_id: str = Field(alias='threadId', description='Wire value `threadId`.')

class DebugSessionFrameVariablesParams(WireModel):
    """Typed DTO for the `debug_session_frame_variables_params` wire shape."""
    expression: str | None = Field(default=None, alias='expression', description='Wire value `expression`.')
    frame_level: int = Field(alias='frameLevel', description='Wire value `frameLevel`.')
    scope: Literal['locals', 'arguments', 'children'] | None = Field(default=None, alias='scope', description='Wire value `scope`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    thread_id: str = Field(alias='threadId', description='Wire value `threadId`.')

class DebugSessionFrameVariablesResultItem(WireModel):
    """Typed DTO for the `debug_session_frame_variables_result_item` wire shape."""
    address: str | None = Field(default=None, alias='address', description='Runtime storage address when DbgEng can report one.')
    child_count: int = Field(alias='childCount', description='Number of direct children that can be requested for this value.')
    expression: str = Field(alias='expression', description='Expression that can be reevaluated or expanded in the owning frame.')
    name: str = Field(alias='name', description='Name shown in the DAP Variables view.')
    type: str = Field(alias='type', description='Native C++ type name when the PDB provides it.')
    value: str = Field(alias='value', description='DbgEng-rendered value for the selected frame.')

class DebugSessionLibraryLoadParams(WireModel):
    """Typed DTO for the `debug_session_library_load_params` wire shape."""
    initializer_symbol: str | None = Field(default=None, alias='initializerSymbol', description='Wire value `initializerSymbol`.')
    library_path: str = Field(alias='libraryPath', description='Wire value `libraryPath`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionMemoryReadParams(WireModel):
    """Typed DTO for the `debug_session_memory_read_params` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    size: int = Field(alias='size', description='Wire value `size`.')

class DebugSessionMemoryReadResult(WireModel):
    """Typed DTO for the `debug_session_memory_read_result` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    complete: Literal[False, True] = Field(alias='complete', description='Wire value `complete`.')
    hex_bytes: str = Field(alias='hexBytes', description='Wire value `hexBytes`.')
    requested_size: int = Field(alias='requestedSize', description='Wire value `requestedSize`.')
    transferred_size: int = Field(alias='transferredSize', description='Wire value `transferredSize`.')

class DebugSessionMemoryRegionsParams(WireModel):
    """Typed DTO for the `debug_session_memory_regions_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionMemoryRegionsResultItem(WireModel):
    """Typed DTO for the `debug_session_memory_regions_result_item` wire shape."""
    executable: Literal[False, True] = Field(alias='executable', description='Wire value `executable`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    readable: Literal[False, True] = Field(alias='readable', description='Wire value `readable`.')
    size: int = Field(alias='size', description='Wire value `size`.')
    start: str = Field(alias='start', description='Wire value `start`.')
    writable: Literal[False, True] = Field(alias='writable', description='Wire value `writable`.')

class DebugSessionMemoryWriteParams(WireModel):
    """Typed DTO for the `debug_session_memory_write_params` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    hex_bytes: str = Field(alias='hexBytes', description='Wire value `hexBytes`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionModulesParams(WireModel):
    """Typed DTO for the `debug_session_modules_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionModulesResultItem(WireModel):
    """Typed DTO for the `debug_session_modules_result_item` wire shape."""
    base: str = Field(alias='base', description='Wire value `base`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    path: str = Field(alias='path', description='Wire value `path`.')
    size: int = Field(alias='size', description='Wire value `size`.')
    symbols_loaded: Literal[False, True] = Field(alias='symbolsLoaded', description='Wire value `symbolsLoaded`.')

class DebugSessionPauseParams(WireModel):
    """Typed DTO for the `debug_session_pause_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionRegistersResultItem(WireModel):
    """Typed DTO for the `debug_session_registers_result_item` wire shape."""
    bit_width: int = Field(alias='bitWidth', description='Wire value `bitWidth`.')
    byte_order: Literal['unknown', 'little', 'big'] | None = Field(default=None, alias='byteOrder', description='Wire value `byteOrder`.')
    flags: Literal[False, True] = Field(alias='flags', description='Wire value `flags`.')
    frame_pointer: Literal[False, True] = Field(alias='framePointer', description='Wire value `framePointer`.')
    general_purpose: Literal[False, True] = Field(alias='generalPurpose', description='Wire value `generalPurpose`.')
    hex_bytes: str | None = Field(default=None, alias='hexBytes', description='Wire value `hexBytes`.')
    instruction_pointer: Literal[False, True] = Field(alias='instructionPointer', description='Wire value `instructionPointer`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    stack_pointer: Literal[False, True] = Field(alias='stackPointer', description='Wire value `stackPointer`.')
    vector: Literal[False, True] = Field(alias='vector', description='Wire value `vector`.')

class DebugSessionSourceResolveParams(WireModel):
    """Typed DTO for the `debug_session_source_resolve_params` wire shape."""
    line: int = Field(alias='line', description='Wire value `line`.')
    module_base: str | None = Field(default=None, alias='moduleBase', description='Wire value `moduleBase`.')
    path: str = Field(alias='path', description='Wire value `path`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionSourceResolveResultItem(WireModel):
    """Typed DTO for the `debug_session_source_resolve_result_item` wire shape."""
    instruction: str = Field(alias='instruction', description='Runtime instruction selected by DbgEng for the source line.')
    module_base: str = Field(alias='moduleBase', description='Runtime base of the module contributing this source entry.')
    module_path: str = Field(alias='modulePath', description='Loaded module path used to distinguish otherwise identical source entries.')

class DebugSessionStackTraceResultItem(WireModel):
    """Typed DTO for the `debug_session_stack_trace_result_item` wire shape."""
    frame_pointer: str | None = Field(default=None, alias='framePointer', description='Wire value `framePointer`.')
    function: str = Field(alias='function', description='Wire value `function`.')
    instruction: str = Field(alias='instruction', description='Wire value `instruction`.')
    level: int = Field(alias='level', description='Wire value `level`.')
    module: str = Field(alias='module', description='Wire value `module`.')
    module_base: str | None = Field(default=None, alias='moduleBase', description='Runtime base of the module owning this frame; used to preserve source identity.')
    module_path: str | None = Field(default=None, alias='modulePath', description='Loaded module path owning this frame when available.')
    native_source: DebugSessionStackTraceResultItemNativeSource | None = Field(default=None, alias='nativeSource', description="PDB source location resolved for this frame's own instruction pointer.")
    source: str = Field(alias='source', description='Wire value `source`.')
    stack_pointer: str | None = Field(default=None, alias='stackPointer', description='Wire value `stackPointer`.')

class DebugSessionStackTraceResultItemNativeSource(WireModel):
    """Typed DTO for the `debug_session_stack_trace_result_item_native_source` wire shape."""
    column: int = Field(alias='column', description='One-based byte column, or zero when the PDB has no column information.')
    line: int = Field(alias='line', description='One-based source line reported by CodeView.')
    path: str = Field(alias='path', description='Source path recorded by the loaded PDB.')
    provider: str = Field(alias='provider', description='Native symbol provider that supplied the source range.')

class DebugSessionStateParams(WireModel):
    """Typed DTO for the `debug_session_state_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionStateResult(WireModel):
    """Typed DTO for the `debug_session_state_result` wire shape."""
    continuation_active: Literal[False, True] | None = Field(default=None, alias='continuationActive', description='Wire value `continuationActive`.')
    current_thread_id: str | None = Field(default=None, alias='currentThreadId', description='Wire value `currentThreadId`.')
    instruction_pointer: str | None = Field(default=None, alias='instructionPointer', description='Wire value `instructionPointer`.')
    pcode_instruction_address: str | None = Field(default=None, alias='pcodeInstructionAddress', description='Original instruction containing the active VM operation.')
    pcode_operation_index: int | None = Field(default=None, alias='pcodeOperationIndex', description='Zero-based operation position within the containing instruction group.')
    pcode_source_line: int | None = Field(default=None, alias='pcodeSourceLine', description='One-based source line attached by the VM program producer.')
    pcode_source_path: str | None = Field(default=None, alias='pcodeSourcePath', description='Optional source file attached by the VM program producer.')
    process: DebugProcessesResultItem | None = Field(default=None, alias='process', description='Wire value `process`.')
    session: DebugSessionsResultItem = Field(alias='session', description='Wire value `session`.')
    trace_position: DebugTraceOpenResultTraceFirstPosition | None = Field(default=None, alias='tracePosition', description='Wire value `tracePosition`.')

class DebugSessionStepLineParams(WireModel):
    """Typed DTO for the `debug_session_step_line_params` wire shape."""
    addresses: list[str] = Field(alias='addresses', description='Runtime VAs for instructions mapped to the current generated C source line.')
    maximum_instructions: int | None = Field(default=None, alias='maximumInstructions', description='Number of instructions to execute before yielding; bounded by the backend.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionStepLineResult(WireModel):
    """Typed DTO for the `debug_session_step_line_result` wire shape."""
    instructions_executed: int = Field(alias='instructionsExecuted', description='Wire value `instructionsExecuted`.')
    line_changed: Literal[False, True] = Field(alias='lineChanged', description='True when execution left the supplied instruction set or could no longer be mapped to it.')
    reason: NotificationsNextResultEventsItemVariant3ParamsVariant1StopReason = Field(alias='reason', description='Wire value `reason`.')

class DebugSessionStepParams(WireModel):
    """Typed DTO for the `debug_session_step_params` wire shape."""
    action: Literal['forward', 'into', 'over', 'out', 'back'] | None = Field(default=None, alias='action', description='Wire value `action`.')
    count: int | None = Field(default=None, alias='count', description='Wire value `count`.')
    granularity: Literal['operation', 'instruction', 'sourceLine'] | None = Field(default=None, alias='granularity', description='Generic virtual-machine stop boundary for P-Code snapshot sessions.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    source_level: Literal[False, True] | None = Field(default=None, alias='sourceLevel', description="Uses DbgEng's PDB source-line stepping for native frames when true.")

class DebugSessionStepResultVariant2(WireModel):
    """Typed DTO for the `debug_session_step_result_variant_2` wire shape."""
    instructions_executed: int = Field(alias='instructionsExecuted', description='Wire value `instructionsExecuted`.')
    position: DebugTraceOpenResultTraceFirstPosition = Field(alias='position', description='Wire value `position`.')
    previous_position: DebugTraceOpenResultTraceFirstPosition = Field(alias='previousPosition', description='Wire value `previousPosition`.')
    reason: Literal['unknown', 'boundary', 'error', 'completed', 'watchpoint', 'exception', 'threadEvent'] = Field(alias='reason', description='Wire value `reason`.')
    steps_executed: int = Field(alias='stepsExecuted', description='Wire value `stepsExecuted`.')

class DebugSessionSymbolResolveParams(WireModel):
    """Typed DTO for the `debug_session_symbol_resolve_params` wire shape."""
    name: str = Field(alias='name', description='Wire value `name`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionSymbolResolveResult(WireModel):
    """Typed DTO for the `debug_session_symbol_resolve_result` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    name: str = Field(alias='name', description='Wire value `name`.')

class DebugSessionThreadSelectParams(WireModel):
    """Typed DTO for the `debug_session_thread_select_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    thread_id: str = Field(alias='threadId', description='Wire value `threadId`.')

class DebugSessionThreadSelectResult(WireModel):
    """Typed DTO for the `debug_session_thread_select_result` wire shape."""
    selected: Literal[False, True] = Field(alias='selected', description='Wire value `selected`.')
    thread_id: str = Field(alias='threadId', description='Wire value `threadId`.')

class DebugSessionThreadsParams(WireModel):
    """Typed DTO for the `debug_session_threads_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionThreadsResultItem(WireModel):
    """Typed DTO for the `debug_session_threads_result_item` wire shape."""
    current: Literal[False, True] = Field(alias='current', description='Wire value `current`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    instruction_pointer: str | None = Field(default=None, alias='instructionPointer', description='Wire value `instructionPointer`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    state: Literal['unknown', 'running', 'stopped', 'exited', 'blocked'] = Field(alias='state', description='Wire value `state`.')

class DebugSessionTraceContinueParams(WireModel):
    """Typed DTO for the `debug_session_trace_continue_params` wire shape."""
    direction: Literal['forward', 'backward'] | None = Field(default=None, alias='direction', description='Wire value `direction`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionTraceInfoParams(WireModel):
    """Typed DTO for the `debug_session_trace_info_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionTracePositionParams(WireModel):
    """Typed DTO for the `debug_session_trace_position_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionTraceSeekParams(WireModel):
    """Typed DTO for the `debug_session_trace_seek_params` wire shape."""
    sequence: str = Field(alias='sequence', description='Wire value `sequence`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    steps: str = Field(alias='steps', description='Wire value `steps`.')

class DebugSessionTraceStepParams(WireModel):
    """Typed DTO for the `debug_session_trace_step_params` wire shape."""
    count: int | None = Field(default=None, alias='count', description='Wire value `count`.')
    direction: Literal['forward', 'backward'] | None = Field(default=None, alias='direction', description='Wire value `direction`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionTraceWatchpointParams(WireModel):
    """Typed DTO for the `debug_session_trace_watchpoint_params` wire shape."""
    access: Literal['read', 'write', 'execute', 'readWrite'] | None = Field(default=None, alias='access', description='Wire value `access`.')
    address: str = Field(alias='address', description='Wire value `address`.')
    direction: Literal['forward', 'backward'] | None = Field(default=None, alias='direction', description='Wire value `direction`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    size: int | None = Field(default=None, alias='size', description='Wire value `size`.')

class DebugSessionWatchpointAddParams(WireModel):
    """Typed DTO for the `debug_session_watchpoint_add_params` wire shape."""
    access: Literal['read', 'write', 'execute', 'readWrite'] | None = Field(default=None, alias='access', description='Wire value `access`.')
    address: str = Field(alias='address', description='Wire value `address`.')
    name: str | None = Field(default=None, alias='name', description='Wire value `name`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    size: int | None = Field(default=None, alias='size', description='Wire value `size`.')

class DebugSessionWatchpointEnableParams(WireModel):
    """Typed DTO for the `debug_session_watchpoint_enable_params` wire shape."""
    enabled: Literal[False, True] = Field(alias='enabled', description='Wire value `enabled`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    watchpoint_id: int = Field(alias='watchpointId', description='Wire value `watchpointId`.')

class DebugSessionWatchpointEnableResult(WireModel):
    """Typed DTO for the `debug_session_watchpoint_enable_result` wire shape."""
    enabled: Literal[False, True] = Field(alias='enabled', description='Wire value `enabled`.')
    watchpoint_id: int = Field(alias='watchpointId', description='Wire value `watchpointId`.')

class DebugSessionWatchpointRemoveParams(WireModel):
    """Typed DTO for the `debug_session_watchpoint_remove_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    watchpoint_id: int = Field(alias='watchpointId', description='Wire value `watchpointId`.')

class DebugSessionWatchpointRemoveResult(WireModel):
    """Typed DTO for the `debug_session_watchpoint_remove_result` wire shape."""
    removed: Literal[False, True] = Field(alias='removed', description='Wire value `removed`.')
    watchpoint_id: int = Field(alias='watchpointId', description='Wire value `watchpointId`.')

class DebugSessionWatchpointsParams(WireModel):
    """Typed DTO for the `debug_session_watchpoints_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class DebugSessionWatchpointsResultItem(WireModel):
    """Typed DTO for the `debug_session_watchpoints_result_item` wire shape."""
    access: Literal['read', 'write', 'execute', 'readWrite'] = Field(alias='access', description='Wire value `access`.')
    address: str = Field(alias='address', description='Wire value `address`.')
    enabled: Literal[False, True] = Field(alias='enabled', description='Wire value `enabled`.')
    hit_count: int | None = Field(default=None, alias='hitCount', description='Wire value `hitCount`.')
    id: int = Field(alias='id', description='Wire value `id`.')
    name: str | None = Field(default=None, alias='name', description='Optional user-facing label retained by the session registry.')
    size: int = Field(alias='size', description='Wire value `size`.')

class DebugSessionsResultItem(WireModel):
    """Typed DTO for the `debug_sessions_result_item` wire shape."""
    kind: Literal['live', 'trace'] = Field(alias='kind', description='Wire value `kind`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    state: Literal['failed', 'running', 'created', 'launching', 'attaching', 'stopped', 'exiting', 'exited', 'detached'] = Field(alias='state', description='Wire value `state`.')

class DebugTraceOpenParams(WireModel):
    """Typed DTO for the `debug_trace_open_params` wire shape."""
    trace_path: str = Field(alias='tracePath', description='Wire value `tracePath`.')

class DebugTraceOpenResult(WireModel):
    """Typed DTO for the `debug_trace_open_result` wire shape."""
    session: DebugSessionsResultItem = Field(alias='session', description='Wire value `session`.')
    trace: DebugTraceOpenResultTrace = Field(alias='trace', description='Wire value `trace`.')

class DebugTraceOpenResultTrace(WireModel):
    """Typed DTO for the `debug_trace_open_result_trace` wire shape."""
    exception_count: int = Field(alias='exceptionCount', description='Wire value `exceptionCount`.')
    first_position: DebugTraceOpenResultTraceFirstPosition = Field(alias='firstPosition', description='Wire value `firstPosition`.')
    keyframe_count: int = Field(alias='keyframeCount', description='Wire value `keyframeCount`.')
    last_position: DebugTraceOpenResultTraceFirstPosition = Field(alias='lastPosition', description='Wire value `lastPosition`.')
    module_count: int = Field(alias='moduleCount', description='Wire value `moduleCount`.')
    peb_address: str = Field(alias='pebAddress', description='Wire value `pebAddress`.')
    process_id: int = Field(alias='processId', description='Wire value `processId`.')
    thread_count: int = Field(alias='threadCount', description='Wire value `threadCount`.')

class DebugTraceOpenResultTraceFirstPosition(WireModel):
    """Typed DTO for the `debug_trace_open_result_trace_first_position` wire shape."""
    sequence: str = Field(alias='sequence', description='Wire value `sequence`.')
    steps: str = Field(alias='steps', description='Wire value `steps`.')

class DecompilerGetParams(WireModel):
    """Typed DTO for the `decompiler_get_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')

class DecompilerGetResult(WireModel):
    """Typed DTO for the `decompiler_get_result` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    language: str = Field(alias='language', description='Wire value `language`.')
    source: str = Field(alias='source', description='Wire value `source`.')
    status: Literal['queued'] | None = Field(default=None, alias='status', description='`queued` means durable generation was accepted and source is not available yet; omitted means ready.')
    version: int = Field(alias='version', description='Wire value `version`.')

class EventsFacetsResult(WireModel):
    """Typed DTO for the `events_facets_result` wire shape."""
    kinds: list[str] = Field(alias='kinds', description='Exact event kinds available in the full project history.')
    sources: list[str] = Field(alias='sources', description='Event-producing services available in the full project history.')
    target_kinds: list[str] = Field(alias='targetKinds', description='Affected aggregate kinds available in the full project history.')

class EventsGetParams(WireModel):
    """Typed DTO for the `events_get_params` wire shape."""
    event_id: str = Field(alias='eventId', description='Wire value `eventId`.')
    snapshot_sequence: str = Field(alias='snapshotSequence', description='Wire value `snapshotSequence`.')

class EventsGetResultVariant2(WireModel):
    """Typed DTO for the `events_get_result_variant_2` wire shape."""
    aggregate_id: str = Field(alias='aggregateId', description='Opaque aggregate identity, visible only in the technical inspector.')
    aggregate_kind: str = Field(alias='aggregateKind', description='Aggregate family recorded by the writer.')
    causation_id: None | str = Field(alias='causationId', description='Earlier command/event identity that caused this event, when recorded.')
    checksum: int = Field(alias='checksum', description='Unsigned payload checksum represented as a JSON integer.')
    correlation_id: str = Field(alias='correlationId', description='Request/event correlation identity, explicitly separate from a logical operation.')
    details_availability: Literal['partial', 'unsupported', 'available'] = Field(alias='detailsAvailability', description='Whether all fields decoded, only a bounded prefix decoded, or no known decoder was available.')
    event_id: str = Field(alias='eventId', description='Opaque event identity.')
    event_type: str = Field(alias='eventType', description='Exact versioned event kind.')
    fields: list[EventsGetResultVariant2FieldsItem] = Field(alias='fields', description='Decoded key/value fields available to the presentation renderer.')
    idempotency_key: str = Field(alias='idempotencyKey', description='Idempotency identity, retained only in the inspector.')
    occurred_at_milliseconds: str = Field(alias='occurredAtMilliseconds', description='Lossless Unix-millisecond event time.')
    payload_bytes: str = Field(alias='payloadBytes', description='Exact canonical payload byte count.')
    payload_complete: Literal[False, True] = Field(alias='payloadComplete', description='False when the canonical payload exceeds the inline inspector bound.')
    payload_encoding: Literal['recode-fields-v1', 'opaque'] = Field(alias='payloadEncoding', description='Event schema used for decoding readable fields or identifying an opaque payload.')
    payload_transfer_encoding: Literal['utf8', 'base64'] = Field(alias='payloadTransferEncoding', description='Safe JSON representation used for the bounded raw payload preview.')
    raw_payload: str = Field(alias='rawPayload', description='Bounded exact payload prefix for technical investigation.')
    schema_version: int = Field(alias='schemaVersion', description='Payload schema used by the event decoder.')
    sequence: str = Field(alias='sequence', description='Lossless project-local event sequence.')
    source: str = Field(alias='source', description='Producer service identity.')
    summary: EventsListResultItemsItem = Field(alias='summary', description='The readable summary paired with this inspector selection.')

class EventsGetResultVariant2FieldsItem(WireModel):
    """Typed DTO for the `events_get_result_variant_2_fields_item` wire shape."""
    key: str = Field(alias='key', description='Wire value `key`.')
    value: str = Field(alias='value', description='Wire value `value`.')

class EventsListParams(WireModel):
    """Typed DTO for the `events_list_params` wire shape."""
    before_sequence: str | None = Field(default=None, alias='beforeSequence', description='Exclusive older-than sequence returned by the preceding page.')
    from_milliseconds: str | None = Field(default=None, alias='fromMilliseconds', description='Inclusive lower Unix-millisecond bound encoded losslessly as decimal text.')
    kind: str | None = Field(default=None, alias='kind', description='Exact versioned event type selected in the kind filter.')
    operation_id: str | None = Field(default=None, alias='operationId', description='Explicit logical operation identity; never inferred from a correlation ID.')
    page_size: int | None = Field(default=None, alias='pageSize', description='Maximum number of compact summaries; the backend caps this at one hundred.')
    query: str | None = Field(default=None, alias='query', description='Literal event-history search text; the backend searches the full SQLite FTS index.')
    snapshot_sequence: str | None = Field(default=None, alias='snapshotSequence', description='Immutable high-water sequence returned by the first page.')
    source: str | None = Field(default=None, alias='source', description='Exact producer service selected in the source filter.')
    target_id: str | None = Field(default=None, alias='targetId', description='Exact affected aggregate identity, primarily supplied by follow-up navigation.')
    target_kind: str | None = Field(default=None, alias='targetKind', description='Exact affected aggregate kind selected in the target filter.')
    to_milliseconds: str | None = Field(default=None, alias='toMilliseconds', description='Exclusive upper Unix-millisecond bound encoded losslessly as decimal text.')

class EventsListResult(WireModel):
    """Typed DTO for the `events_list_result` wire shape."""
    items: list[EventsListResultItemsItem] = Field(alias='items', description='Bounded readable summaries in descending commit sequence.')
    next_sequence: None | str = Field(alias='nextSequence', description='Exclusive sequence cursor for the next older page, or null at the end.')
    page_size: int = Field(alias='pageSize', description='Requested bounded page size.')
    snapshot_sequence: str = Field(alias='snapshotSequence', description='Immutable maximum sequence shared by every follow-up page and inspector read.')

class EventsListResultItemsItem(WireModel):
    """Typed DTO for the `events_list_result_items_item` wire shape."""
    aggregate_kind: str = Field(alias='aggregateKind', description='Affected object family, kept as supporting context rather than a technical ID.')
    description: str = Field(alias='description', description='Detailed backend explanation of the project state represented by this event.')
    event_id: str = Field(alias='eventId', description='Opaque stable identity used only to select the inspector record.')
    kind: str = Field(alias='kind', description='Exact versioned kind retained by the event writer and kind filter.')
    occurred_at_milliseconds: str = Field(alias='occurredAtMilliseconds', description='Lossless Unix-millisecond event time.')
    operation_id: None | str = Field(alias='operationId', description='Explicit operation identity when the writer stored one; null for legacy/unannotated records.')
    payload_bytes: str = Field(alias='payloadBytes', description='Exact serialized payload byte count, shown in inspector metadata.')
    sequence: str = Field(alias='sequence', description='Lossless project-local commit sequence.')
    source: str = Field(alias='source', description='Service that produced the event.')
    summary: str = Field(alias='summary', description='Short current-value parameters that do not imply unknown before-state.')
    title: str = Field(alias='title', description='Human-readable action title for the prominent history row.')

class FunctionDependenciesParams(WireModel):
    """Typed DTO for the `function_dependencies_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')

class FunctionDependentsParams(WireModel):
    """Typed DTO for the `function_dependents_params` wire shape."""
    after_function_id: str | None = Field(default=None, alias='afterFunctionId', description='Wire value `afterFunctionId`.')
    entity_id: str | None = Field(default=None, alias='entityId', description='Stable reverse-index identity; provide this or entityName.')
    entity_kind: Literal['function', 'other', 'globalSymbol', 'dataType', 'structureField', 'enumValue', 'functionParameter', 'functionReturn', 'memoryRegion', 'callTarget', 'namespaceId'] = Field(alias='entityKind', description='Wire value `entityKind`.')
    entity_name: str | None = Field(default=None, alias='entityName', description='Exact current name or namespace-qualified name resolved by the backend; provide this or entityId.')
    facet: str | None = Field(default=None, alias='facet', description='Wire value `facet`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')

class FunctionDependentsResult(WireModel):
    """Typed DTO for the `function_dependents_result` wire shape."""
    complete: Literal[False, True] = Field(alias='complete', description='Wire value `complete`.')
    coverage: Literal['unknown', 'partial', 'complete'] = Field(alias='coverage', description='Wire value `coverage`.')
    entity_id: str = Field(alias='entityId', description='Canonical stable identity resolved from entityId or entityName.')
    entity_kind: Literal['function', 'other', 'globalSymbol', 'dataType', 'structureField', 'enumValue', 'functionParameter', 'functionReturn', 'memoryRegion', 'callTarget', 'namespaceId'] = Field(alias='entityKind', description='Wire value `entityKind`.')
    function_details: FunctionDependentsResultFunctionDetails | None = Field(default=None, alias='functionDetails', description='Optional display metadata keyed by the exact stable IDs in `functions`; absent entries render as their ID.')
    functions: list[str] = Field(alias='functions', description='Wire value `functions`.')
    indexed_revision: int = Field(alias='indexedRevision', description='Wire value `indexedRevision`.')
    next_cursor: None | str = Field(alias='nextCursor', description='Wire value `nextCursor`.')

class FunctionDependentsResultFunctionDetails(WireModel):
    """Typed DTO for the `function_dependents_result_function_details` wire shape."""
    pass

class FunctionDependentsResultFunctionDetailsAdditionalValue(WireModel):
    """Typed DTO for the `function_dependents_result_function_details_additional_value` wire shape."""
    name: str = Field(alias='name', description='Current function name, or its canonical address-derived name when no semantic name exists.')
    namespace_name: str | None = Field(default=None, alias='namespaceName', description='Optional C++ namespace path used to render a fully qualified function name.')

class FunctionGetParams(WireModel):
    """Typed DTO for the `function_get_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')

class FunctionGetResult(WireModel):
    """Typed DTO for the `function_get_result` wire shape."""
    architecture: str | None = Field(default=None, alias='architecture', description='Canonical architecture identifier used by the TTD snapshot adapter.')
    block_count: int = Field(alias='blockCount', description='Wire value `blockCount`.')
    calling_convention: str = Field(alias='callingConvention', description='Wire value `callingConvention`.')
    end: str = Field(alias='end', description='Wire value `end`.')
    entry: str = Field(alias='entry', description='Wire value `entry`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    listing_state_stale: Literal[False, True] | None = Field(default=None, alias='listingStateStale', description='True when an instruction overlay invalidated graph and membership data pending reanalysis.')
    locals: list[FunctionGetResultLocalsItem] = Field(alias='locals', description='Wire value `locals`.')
    module: str | None = Field(default=None, alias='module', description='Loaded PE module name used with `relativeEntry` as the stable function identity.')
    name: str = Field(alias='name', description='Wire value `name`.')
    namespace: str = Field(alias='namespace', description='Wire value `namespace`.')
    parameter_count: int = Field(alias='parameterCount', description='Wire value `parameterCount`.')
    parameters: list[FunctionGetResultParametersItem] = Field(alias='parameters', description='Wire value `parameters`.')
    pointer_width: int | None = Field(default=None, alias='pointerWidth', description='Pointer width in bits for the analyzed image.')
    prototype: FunctionGetResultPrototype | None = Field(default=None, alias='prototype', description='Editable canonical or recovered prototype; absent when no usable native ABI is available.')
    prototype_fingerprint: str | None = Field(default=None, alias='prototypeFingerprint', description='Backend-computed ABI token embedded in generated tests to reject stale snapshots.')
    relative_entry: str | None = Field(default=None, alias='relativeEntry', description='Stable image-relative entry used by snapshot identity, represented as decimal text for 64-bit safety.')
    return_type: str = Field(alias='returnType', description='Wire value `returnType`.')
    signature: str = Field(alias='signature', description='Wire value `signature`.')
    source_files: FunctionGetResultSourceFiles | None = Field(default=None, alias='sourceFiles', description='Current generated declaration and definition owners used by Edit Function.')

class FunctionGetResultLocalsItem(WireModel):
    """Typed DTO for the `function_get_result_locals_item` wire shape."""
    display_type: str = Field(alias='displayType', description='Wire value `displayType`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')

class FunctionGetResultParametersItem(WireModel):
    """Typed DTO for the `function_get_result_parameters_item` wire shape."""
    display_type: str = Field(alias='displayType', description='Wire value `displayType`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    type_id: str | None = Field(default=None, alias='typeId', description='Wire value `typeId`.')

class FunctionGetResultPrototype(WireModel):
    """Typed DTO for the `function_get_result_prototype` wire shape."""
    calling_convention: str = Field(alias='callingConvention', description='Wire value `callingConvention`.')
    comment: str | None = Field(default=None, alias='comment', description='User documentation for the function/prototype represented by this signature.')
    compiler_spec_id: str | None = Field(default=None, alias='compilerSpecId', description='Wire value `compilerSpecId`.')
    inline: Literal[False, True] = Field(alias='inline', description='Wire value `inline`.')
    no_return: Literal[False, True] = Field(alias='noReturn', description='Wire value `noReturn`.')
    parameters: list[FunctionGetResultPrototypeParametersItem] = Field(alias='parameters', description='Wire value `parameters`.')
    return_storage: FunctionGetResultPrototypeParametersItemStorage | None = Field(default=None, alias='returnStorage', description='Wire value `returnStorage`.')
    return_type_id: str = Field(alias='returnTypeId', description='Wire value `returnTypeId`.')
    return_type_name: str = Field(alias='returnTypeName', description='Wire value `returnTypeName`.')
    this_call: Literal[False, True] | None = Field(default=None, alias='thisCall', description='Wire value `thisCall`.')
    varargs: Literal[False, True] = Field(alias='varargs', description='Wire value `varargs`.')

class FunctionGetResultPrototypeParametersItem(WireModel):
    """Typed DTO for the `function_get_result_prototype_parameters_item` wire shape."""
    comment: str | None = Field(default=None, alias='comment', description='Wire value `comment`.')
    display_type: str = Field(alias='displayType', description='Wire value `displayType`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    ordinal: int = Field(alias='ordinal', description='Wire value `ordinal`.')
    storage: FunctionGetResultPrototypeParametersItemStorage | None = Field(default=None, alias='storage', description='Backend-reported single ABI location, absent when storage is unknown or multi-piece.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')

class FunctionGetResultPrototypeParametersItemStorage(WireModel):
    """Typed DTO for the `function_get_result_prototype_parameters_item_storage` wire shape."""
    kind: Literal['register', 'memory', 'stack'] = Field(alias='kind', description='Wire value `kind`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    value: str = Field(alias='value', description='Wire value `value`.')

class FunctionGetResultSourceFiles(WireModel):
    """Typed DTO for the `function_get_result_source_files` wire shape."""
    declaration_file_id: None | str | None = Field(default=None, alias='declarationFileId', description='Wire value `declarationFileId`.')
    declaration_path: str = Field(alias='declarationPath', description='Wire value `declarationPath`.')
    definition_file_id: None | str | None = Field(default=None, alias='definitionFileId', description='Wire value `definitionFileId`.')
    definition_path: str = Field(alias='definitionPath', description='Wire value `definitionPath`.')

class FunctionPrototypeSearchParams(WireModel):
    """Typed DTO for the `function_prototype_search_params` wire shape."""
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    query: str = Field(alias='query', description='Wire value `query`.')

class FunctionPrototypeSearchResult(WireModel):
    """Typed DTO for the `function_prototype_search_result` wire shape."""
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    results: list[FunctionPrototypeSearchResultResultsItem] = Field(alias='results', description='Wire value `results`.')

class FunctionPrototypeSearchResultResultsItem(WireModel):
    """Typed DTO for the `function_prototype_search_result_results_item` wire shape."""
    entry: str | None = Field(default=None, alias='entry', description='Wire value `entry`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: Literal['function', 'type'] = Field(alias='kind', description='Wire value `kind`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    path: str | None = Field(default=None, alias='path', description='Wire value `path`.')

class FunctionPrototypeSetParams(WireModel):
    """Typed DTO for the `function_prototype_set_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    prototype: FunctionGetResultPrototype = Field(alias='prototype', description='Wire value `prototype`.')

class FunctionPrototypeSetResult(WireModel):
    """Typed DTO for the `function_prototype_set_result` wire shape."""
    changed_files: list[str] = Field(alias='changedFiles', description='Wire value `changedFiles`.')
    entity_id: str = Field(alias='entityId', description='Wire value `entityId`.')
    invalidated_files: list[str] = Field(alias='invalidatedFiles', description='Wire value `invalidatedFiles`.')
    publication_pending: Literal[False, True] | None = Field(default=None, alias='publicationPending', description='True when the exact generated file invalidation is queued for background publication.')
    removed_files: list[str] = Field(alias='removedFiles', description='Wire value `removedFiles`.')
    source_version: int = Field(alias='sourceVersion', description='Wire value `sourceVersion`.')

class FunctionReportsGenerateParams(WireModel):
    """Typed DTO for the `function_reports_generate_params` wire shape."""
    cursor: FunctionReportsGenerateParamsCursor | None = Field(default=None, alias='cursor', description='Exclusive continuation key returned by the preceding catalog page; cannot be combined with functionIds.')
    function_ids: list[str] | None = Field(default=None, alias='functionIds', description='Omit to read one address-ordered keyset page; supplied IDs must be unique and non-empty.')
    limit: int | None = Field(default=None, alias='limit', description='Positive page size or selected-report cap, from 1 through 64. Defaults to 16.')

class FunctionReportsGenerateParamsCursor(WireModel):
    """Typed DTO for the `function_reports_generate_params_cursor` wire shape."""
    entry_address: str = Field(alias='entryAddress', description='Wire value `entryAddress`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')

class FunctionReportsGenerateResult2(WireModel):
    """Typed DTO for the `function_reports_generate_result_2` wire shape."""
    function_order: str = Field(alias='functionOrder', description='Wire value `functionOrder`.')
    generated_function_count: int = Field(alias='generatedFunctionCount', description='Wire value `generatedFunctionCount`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    limit: None | int = Field(alias='limit', description='Wire value `limit`.')
    next_cursor: None | FunctionReportsGenerateResult2NextCursorVariant2 = Field(alias='nextCursor', description='Wire value `nextCursor`.')
    reports: list[FunctionReportsGenerateResult2ReportsItem] = Field(alias='reports', description='Wire value `reports`.')
    total_function_count: int = Field(alias='totalFunctionCount', description='Exact project function row count from the indexed projection.')
    total_local_function_count: None | int = Field(alias='totalLocalFunctionCount', description='Exact for a fully resident catalog; null when the project is larger than the bounded resident catalog.')

class FunctionReportsGenerateResult2NextCursorVariant2(WireModel):
    """Typed DTO for the `function_reports_generate_result_2_next_cursor_variant_2` wire shape."""
    entry_address: str = Field(alias='entryAddress', description='Wire value `entryAddress`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')

class FunctionReportsGenerateResult2ReportsItem(WireModel):
    """Typed DTO for the `function_reports_generate_result_2_reports_item` wire shape."""
    entry_address: str = Field(alias='entryAddress', description='Wire value `entryAddress`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    markdown: str = Field(alias='markdown', description='Wire value `markdown`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    original_instruction_count: int = Field(alias='originalInstructionCount', description='Wire value `originalInstructionCount`.')
    pcode_operation_count: int = Field(alias='pcodeOperationCount', description='Wire value `pcodeOperationCount`.')

class FunctionResolveAddressParams(WireModel):
    """Typed DTO for the `function_resolve_address_params` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')

class GlobalGetParams(WireModel):
    """Typed DTO for the `global_get_params` wire shape."""
    global_id: str = Field(alias='globalId', description='Wire value `globalId`.')

class GlobalGetResult(WireModel):
    """Typed DTO for the `global_get_result` wire shape."""
    id: str = Field(alias='id', description='Wire value `id`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    namespace_name: str = Field(alias='namespaceName', description='Current namespace path; empty means the global namespace.')
    relative_path: str = Field(alias='relativePath', description='Wire value `relativePath`.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')

class HighPcodeGetParams(WireModel):
    """Typed DTO for the `high_pcode_get_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    mode: Literal['full', 'simplified'] | None = Field(default=None, alias='mode', description='Wire value `mode`.')

class HighPcodeGetResult(WireModel):
    """Typed DTO for the `high_pcode_get_result` wire shape."""
    edge_only_value_ids: list[str] | None = Field(default=None, alias='edgeOnlyValueIds', description='Simplified-mode temporaries or unnamed register values retained as records but rendered as labeled operation edges.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    high_control_flow_blocks: list[HighPcodeGetResultHighControlFlowBlocksItem] | None = Field(default=None, alias='highControlFlowBlocks', description="Native control-flow blocks owning the graph's operations.")
    high_control_flow_edges: list[HighPcodeGetResultHighControlFlowEdgesItem] | None = Field(default=None, alias='highControlFlowEdges', description='Native control-flow edges with reciprocal endpoint slots for phi routing.')
    instructions: list[HighPcodeGetResultInstructionsItem] = Field(alias='instructions', description='Wire value `instructions`.')
    local_variables: list[HighPcodeGetResultLocalVariablesItem] | None = Field(default=None, alias='localVariables', description='Native recovered local symbols, including stack arrays without selectable Clang variable tokens.')
    mode: Literal['full', 'simplified'] | None = Field(default=None, alias='mode', description='Mode returned by the backend; absent only in legacy responses.')
    operations: list[HighPcodeGetResultOperationsItem] = Field(alias='operations', description='Wire value `operations`.')
    text: str = Field(alias='text', description='Wire value `text`.')
    values: list[HighPcodeGetResultValuesItem] = Field(alias='values', description='Wire value `values`.')
    version: int = Field(alias='version', description='Wire value `version`.')

class HighPcodeGetResultHighControlFlowBlocksItem(WireModel):
    """Typed DTO for the `high_pcode_get_result_high_control_flow_blocks_item` wire shape."""
    address_space: str = Field(alias='addressSpace', description='Native address-space name for the block entry.')
    entry_address: None | str = Field(alias='entryAddress', description='Entry instruction address, or null when the native block has no exact entry address.')
    id: int = Field(alias='id', description='Function-local identity shared by High P-Code operations and CFG edges.')

class HighPcodeGetResultHighControlFlowEdgesItem(WireModel):
    """Typed DTO for the `high_pcode_get_result_high_control_flow_edges_item` wire shape."""
    back_edge: Literal[False, True] = Field(alias='backEdge', description='Whether the native graph marks this as a loop back edge.')
    branch_condition_value: None | int | None = Field(default=None, alias='branchConditionValue', description='DFG-local value ID from native CBRANCH input one, or null when unavailable.')
    condition_boolean_flip: None | bool | None = Field(default=None, alias='conditionBooleanFlip', description='Raw native PcodeOp Boolean-flip flag, or null when no CBRANCH is captured.')
    condition_state: Literal['unknown', 'noCondition', 'cbranch'] | None = Field(default=None, alias='conditionState', description='Native classification; omitted only by older backend responses.')
    default_switch: Literal[False, True] = Field(alias='defaultSwitch', description='Whether the native graph marks this as a switch default edge.')
    fallthrough_when_true: None | bool | None = Field(default=None, alias='fallthroughWhenTrue', description='Raw native fall-through polarity flag, or null when no CBRANCH is captured.')
    goto_edge: Literal[False, True] = Field(alias='gotoEdge', description='Whether the native graph marks this as an unstructured goto.')
    incoming_ordinal: int = Field(alias='incomingOrdinal', description='Paired incoming slot on the target block.')
    irreducible: Literal[False, True] = Field(alias='irreducible', description='Whether the native graph marks this edge as irreducible.')
    loop_edge: Literal[False, True] = Field(alias='loopEdge', description='Whether the native graph marks this as part of a loop.')
    loop_exit: Literal[False, True] = Field(alias='loopExit', description='Whether the native graph marks this as a loop exit.')
    native_true_edge: None | bool | None = Field(default=None, alias='nativeTrueEdge', description='Whether this is the native true output, or null when output identity is ambiguous.')
    outgoing_ordinal: int = Field(alias='outgoingOrdinal', description='Outgoing slot on the source block, preserving parallel edges.')
    source_block: int = Field(alias='sourceBlock', description='Source High CFG block identity.')
    target_block: int = Field(alias='targetBlock', description='Target High CFG block identity.')

class HighPcodeGetResultInstructionsItem(WireModel):
    """Typed DTO for the `high_pcode_get_result_instructions_item` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    length: int = Field(alias='length', description='Wire value `length`.')
    mnemonic: str | None = Field(default=None, alias='mnemonic', description='Wire value `mnemonic`.')
    operations: list[str] = Field(alias='operations', description='Wire value `operations`.')

class HighPcodeGetResultLocalVariablesItem(WireModel):
    """Typed DTO for the `high_pcode_get_result_local_variables_item` wire shape."""
    display_type: str = Field(alias='displayType', description='Best available source-language spelling for the local type.')
    first_use_address: str | None = Field(default=None, alias='firstUseAddress', description='First-use scope for a mapped local that shares storage with another lifetime.')
    id: str = Field(alias='id', description='Stable function-scoped symbol identity shared with matching SSA values.')
    name: str = Field(alias='name', description='Current decompiler or project-overlay variable name.')
    storage: list[HighPcodeGetResultLocalVariablesItemStorageItem] = Field(alias='storage', description='All native mapped storage pieces assigned to this local symbol.')
    type_id: str = Field(alias='typeId', description='Stable data-type identity assigned by native decompilation.')

class HighPcodeGetResultLocalVariablesItemStorageItem(WireModel):
    """Typed DTO for the `high_pcode_get_result_local_variables_item_storage_item` wire shape."""
    offset: str = Field(alias='offset', description='Byte offset within the address space, preserved as text for 64-bit safety.')
    register_name: str | None = Field(default=None, alias='registerName', description='Language-resolved register name when this piece belongs to register space.')
    size: int = Field(alias='size', description='Number of bytes occupied by this storage piece.')
    space: str = Field(alias='space', description='Native address-space name, such as register, stack, or unique.')

class HighPcodeGetResultOperationsItem(WireModel):
    """Typed DTO for the `high_pcode_get_result_operations_item` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    address_space: str = Field(alias='addressSpace', description='Wire value `addressSpace`.')
    category: Literal['memory', 'other', 'call', 'branch', 'arithmetic', 'comparison', 'merge', 'cast'] = Field(alias='category', description='Wire value `category`.')
    clang_node_ids: list[int] = Field(alias='clangNodeIds', description='Wire value `clangNodeIds`.')
    display: str = Field(alias='display', description='Wire value `display`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    input_provenance: list[HighPcodeGetResultOperationsItemInputProvenanceItem] | None = Field(default=None, alias='inputProvenance', description='Per-input origin paths; the array indices correspond to `inputs`.')
    inputs: list[str] = Field(alias='inputs', description='Wire value `inputs`.')
    memory_space: None | str | None = Field(default=None, alias='memorySpace', description='Optional native memory target used to explain LOAD/STORE expressions in graph labels.')
    opcode: str = Field(alias='opcode', description='Wire value `opcode`.')
    opcode_value: int = Field(alias='opcodeValue', description='Wire value `opcodeValue`.')
    output: None | str = Field(alias='output', description='Wire value `output`.')
    parent_block: None | int | None = Field(default=None, alias='parentBlock', description='Function-local native High CFG block that owns this operation, if known.')
    phi_inputs: list[HighPcodeGetResultOperationsItemPhiInputsItem] | None = Field(default=None, alias='phiInputs', description='MULTIEQUAL input-to-predecessor mapping in original operand order; empty for other opcodes.')
    provenance: HighPcodeGetResultOperationsItemProvenance | None = Field(default=None, alias='provenance', description='Original native operations represented by this simplified graph node.')

class HighPcodeGetResultOperationsItemInputProvenanceItem(WireModel):
    """Typed DTO for the `high_pcode_get_result_operations_item_input_provenance_item` wire shape."""
    bypassed_operation_addresses: list[str] = Field(alias='bypassedOperationAddresses', description='Operation addresses corresponding by index to the bypassed operation identities.')
    bypassed_operation_ids: list[str] = Field(alias='bypassedOperationIds', description='Wire value `bypassedOperationIds`.')
    original_value_ids: list[str] = Field(alias='originalValueIds', description='Wire value `originalValueIds`.')
    source_value_id: str = Field(alias='sourceValueId', description='Wire value `sourceValueId`.')

class HighPcodeGetResultOperationsItemPhiInputsItem(WireModel):
    """Typed DTO for the `high_pcode_get_result_operations_item_phi_inputs_item` wire shape."""
    incoming_ordinal: None | int = Field(alias='incomingOrdinal', description='Matching incoming edge slot on the phi block, or null when unknown.')
    operand_ordinal: int = Field(alias='operandOrdinal', description='Zero-based input position in the original MULTIEQUAL operation.')
    predecessor_block: None | int = Field(alias='predecessorBlock', description='High CFG block that supplied this input, or null when the native route is unavailable.')
    predecessor_outgoing_ordinal: None | int = Field(alias='predecessorOutgoingOrdinal', description='Outgoing edge slot on the predecessor block, or null when unknown.')

class HighPcodeGetResultOperationsItemProvenance(WireModel):
    """Typed DTO for the `high_pcode_get_result_operations_item_provenance` wire shape."""
    original_operation_ids: list[str] = Field(alias='originalOperationIds', description='Wire value `originalOperationIds`.')
    original_value_ids: list[str] = Field(alias='originalValueIds', description='Wire value `originalValueIds`.')

class HighPcodeGetResultValuesItem(WireModel):
    """Typed DTO for the `high_pcode_get_result_values_item` wire shape."""
    defining_operation_id: str | None = Field(default=None, alias='definingOperationId', description='Wire value `definingOperationId`.')
    display_type: str | None = Field(default=None, alias='displayType', description='Best available source type spelling for the associated symbol.')
    first_use_address: str | None = Field(default=None, alias='firstUseAddress', description='First mapped-symbol use address, used to distinguish locals that reuse the same storage.')
    high_variable: str | None = Field(default=None, alias='highVariable', description='Wire value `highVariable`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: Literal['unknown', 'constant', 'parameter', 'register', 'memory', 'stack', 'temporary'] = Field(alias='kind', description='Wire value `kind`.')
    label: str = Field(alias='label', description='Wire value `label`.')
    offset: str = Field(alias='offset', description='Wire value `offset`.')
    provenance: HighPcodeGetResultOperationsItemProvenance | None = Field(default=None, alias='provenance', description='Original SSA values and bypassed COPY operations represented by this simplified value.')
    referenced_operation_id: str | None = Field(default=None, alias='referencedOperationId', description='Stable DFG-local operation targeted by an `iop` pseudo-value, when the backend can resolve it.')
    register_name: str | None = Field(default=None, alias='registerName', description="Language-resolved physical register name for this value's exact register-space range.")
    size: int = Field(alias='size', description='Wire value `size`.')
    space: str = Field(alias='space', description='Wire value `space`.')
    symbol_id: str | None = Field(default=None, alias='symbolId', description='Stable source-symbol identity when this storage value belongs to a generated C variable.')
    symbol_name: str | None = Field(default=None, alias='symbolName', description='Current generated C identifier after project rename overlays are applied.')
    uses: list[str] = Field(alias='uses', description='Wire value `uses`.')

class InstructionDeleteParams(WireModel):
    """Typed DTO for the `instruction_delete_params` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')

class InstructionDeleteResult(WireModel):
    """Typed DTO for the `instruction_delete_result` wire shape."""
    cfg: CfgGetResult = Field(alias='cfg', description='Wire value `cfg`.')
    deleted_address: str = Field(alias='deletedAddress', description='Wire value `deletedAddress`.')
    function: FunctionGetResult = Field(alias='function', description='Wire value `function`.')
    instruction_version: int = Field(alias='instructionVersion', description='Wire value `instructionVersion`.')

class InstructionOverrideParams(WireModel):
    """Typed DTO for the `instruction_override_params` wire shape."""
    address: str | None = Field(default=None, alias='address', description='Required for edits; omitted for history toggles.')
    base_producer_id: str | None = Field(default=None, alias='baseProducerId', description='Base producer used for optimistic publication validation.')
    base_publication_id: str | None = Field(default=None, alias='basePublicationId', description='Base publication identity; edits conflict if it is no longer active.')
    bytes: str | None = Field(default=None, alias='bytes', description='Full replacement bytes encoded as a hexadecimal string.')
    context: ProjectMigrateResultManifestEntityCounts | None = Field(default=None, alias='context', description='Named processor context values layered at the address.')
    expected_revision: int | None = Field(default=None, alias='expectedRevision', description='Optional project revision fence captured with the Listing read.')
    image_id: str = Field(alias='imageId', description='Image whose active listing instruction is edited.')
    instruction_mask: str | None = Field(default=None, alias='instructionMask', description='Instruction mask encoded as a hexadecimal string.')
    module_id: str | None = Field(default=None, alias='moduleId', description='Module identity that owns the selected immutable base scope.')
    operation: Literal['replace', 'undefine', 'set_mask', 'set_context', 'revert', 'restore'] = Field(alias='operation', description='Sparse edit or history toggle to append.')
    override_id: str | None = Field(default=None, alias='overrideId', description='Stable event identity supplied by clients that retry writes.')
    target_override_id: str | None = Field(default=None, alias='targetOverrideId', description='Existing override row toggled by a history operation.')

class InstructionOverrideResult(WireModel):
    """Typed DTO for the `instruction_override_result` wire shape."""
    address: str | None = Field(default=None, alias='address', description='Address changed by an edit; omitted for history toggles.')
    operation: Literal['replace', 'undefine', 'set_mask', 'set_context', 'revert', 'restore'] = Field(alias='operation', description='Operation accepted by the backend.')
    override_id: str = Field(alias='overrideId', description='Stable ID assigned to the durable overlay event.')
    revision: int = Field(alias='revision', description='Project revision containing the committed event.')

class InstructionsGetParams(WireModel):
    """Typed DTO for the `instructions_get_params` wire shape."""
    end_address: str = Field(alias='endAddress', description='Wire value `endAddress`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    max_instructions: int | None = Field(default=None, alias='maxInstructions', description='Wire value `maxInstructions`.')
    start_address: str = Field(alias='startAddress', description='Wire value `startAddress`.')

class InstructionsGetResult(WireModel):
    """Typed DTO for the `instructions_get_result` wire shape."""
    end_address: str = Field(alias='endAddress', description='Wire value `endAddress`.')
    has_more_after: Literal[False, True] = Field(alias='hasMoreAfter', description='Wire value `hasMoreAfter`.')
    has_more_before: Literal[False, True] = Field(alias='hasMoreBefore', description='Wire value `hasMoreBefore`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    instructions: list[InstructionsGetResultInstructionsItem] = Field(alias='instructions', description='Wire value `instructions`.')
    start_address: str = Field(alias='startAddress', description='Wire value `startAddress`.')
    version: int = Field(alias='version', description='Wire value `version`.')

class InstructionsGetResultInstructionsItem(WireModel):
    """Typed DTO for the `instructions_get_result_instructions_item` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    block_id: str = Field(alias='blockId', description='Wire value `blockId`.')
    bytes: str = Field(alias='bytes', description='Wire value `bytes`.')
    is_block_entry: Literal[False, True] = Field(alias='isBlockEntry', description='Wire value `isBlockEntry`.')
    is_deleted: Literal[False, True] = Field(alias='isDeleted', description='Wire value `isDeleted`.')
    label: str | None = Field(default=None, alias='label', description='Wire value `label`.')
    mnemonic: str = Field(alias='mnemonic', description='Wire value `mnemonic`.')
    operands: str = Field(alias='operands', description='Wire value `operands`.')
    pcode: list[InstructionsGetResultInstructionsItemPcodeItem] | None = Field(default=None, alias='pcode', description='Optional backend-owned p-code used by analysis views that opt into expansion.')

class InstructionsGetResultInstructionsItemPcodeItem(WireModel):
    """Typed DTO for the `instructions_get_result_instructions_item_pcode_item` wire shape."""
    id: str = Field(alias='id', description='Wire value `id`.')
    registers: list[InstructionsGetResultInstructionsItemPcodeItemRegistersItem] = Field(alias='registers', description='Wire value `registers`.')
    text: str = Field(alias='text', description='Wire value `text`.')
    varnodes: list[InstructionsGetResultInstructionsItemPcodeItemVarnodesItem] | None = Field(default=None, alias='varnodes', description='Native storage operands used to render interactive hovers in the listing.')

class InstructionsGetResultInstructionsItemPcodeItemRegistersItem(WireModel):
    """Typed DTO for the `instructions_get_result_instructions_item_pcode_item_registers_item` wire shape."""
    description: str = Field(alias='description', description='Wire value `description`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    width: int = Field(alias='width', description='Wire value `width`.')

class InstructionsGetResultInstructionsItemPcodeItemVarnodesItem(WireModel):
    """Typed DTO for the `instructions_get_result_instructions_item_pcode_item_varnodes_item` wire shape."""
    kind: Literal['constant', 'register', 'unique', 'memory', 'stack', 'other'] = Field(alias='kind', description='Wire value `kind`.')
    offset: str = Field(alias='offset', description='Wire value `offset`.')
    size: int = Field(alias='size', description='Wire value `size`.')
    space: str = Field(alias='space', description='Wire value `space`.')
    token: str = Field(alias='token', description='Wire value `token`.')

class ListingBookmarkCreateParams(WireModel):
    """Typed DTO for the `listing_bookmark_create_params` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    color: Literal['blue', 'green', 'yellow', 'red', 'purple'] = Field(alias='color', description='Wire value `color`.')
    comment: str = Field(alias='comment', description='Wire value `comment`.')
    entry_id: str = Field(alias='entryId', description='Wire value `entryId`.')

class ListingBookmarkDeleteParams(WireModel):
    """Typed DTO for the `listing_bookmark_delete_params` wire shape."""
    bookmark_id: str = Field(alias='bookmarkId', description='Wire value `bookmarkId`.')

class ListingBookmarkDeleteResult(WireModel):
    """Typed DTO for the `listing_bookmark_delete_result` wire shape."""
    bookmark_id: str = Field(alias='bookmarkId', description='Wire value `bookmarkId`.')

class ListingBookmarkGetParams(WireModel):
    """Typed DTO for the `listing_bookmark_get_params` wire shape."""
    bookmark_id: str = Field(alias='bookmarkId', description='Wire value `bookmarkId`.')

class ListingBookmarkUpdateParams(WireModel):
    """Typed DTO for the `listing_bookmark_update_params` wire shape."""
    bookmark_id: str = Field(alias='bookmarkId', description='Wire value `bookmarkId`.')
    color: Literal['blue', 'green', 'yellow', 'red', 'purple'] = Field(alias='color', description='Wire value `color`.')
    comment: str = Field(alias='comment', description='Wire value `comment`.')

class ListingBookmarksParams(WireModel):
    """Typed DTO for the `listing_bookmarks_params` wire shape."""
    cursor: ListingBookmarksParamsCursor | None = Field(default=None, alias='cursor', description='Exclusive continuation from the previous response.')
    limit: int = Field(alias='limit', description='Requested rows, from one through the backend maximum of 512.')

class ListingBookmarksParamsCursor(WireModel):
    """Typed DTO for the `listing_bookmarks_params_cursor` wire shape."""
    id: str = Field(alias='id', description='Wire value `id`.')
    last_modified: int = Field(alias='lastModified', description='Wire value `lastModified`.')

class ListingBookmarksResult(WireModel):
    """Typed DTO for the `listing_bookmarks_result` wire shape."""
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    items: list[ListingRangeResultEntriesItemVariant1Bookmark] = Field(alias='items', description='Wire value `items`.')
    next_cursor: None | ListingBookmarksParamsCursor = Field(alias='nextCursor', description='Wire value `nextCursor`.')

class ListingBreakpointSetParams(WireModel):
    """Typed DTO for the `listing_breakpoint_set_params` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    enabled: Literal[False, True] = Field(alias='enabled', description='Wire value `enabled`.')
    entry_id: str = Field(alias='entryId', description='Wire value `entryId`.')
    name: str | None = Field(default=None, alias='name', description='Wire value `name`.')
    one_shot: Literal[False, True] | None = Field(default=None, alias='oneShot', description='Wire value `oneShot`.')

class ListingDataSetTypeParams(WireModel):
    """Typed DTO for the `listing_data_set_type_params` wire shape."""
    address: str = Field(alias='address', description='Exact selected address where the typed object begins.')
    image_id: str = Field(alias='imageId', description='Image that owns the selected address.')
    type_id: str = Field(alias='typeId', description='Canonical object type to persist at this address.')

class ListingEdgesParams(WireModel):
    """Typed DTO for the `listing_edges_params` wire shape."""
    end_position: int = Field(alias='endPosition', description='Wire value `endPosition`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    start_position: int = Field(alias='startPosition', description='Wire value `startPosition`.')

class ListingEdgesResult(WireModel):
    """Typed DTO for the `listing_edges_result` wire shape."""
    edges: list[ListingEdgesResultEdgesItem] = Field(alias='edges', description='Wire value `edges`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    version: int = Field(alias='version', description='Wire value `version`.')

class ListingEdgesResultEdgesItem(WireModel):
    """Typed DTO for the `listing_edges_result_edges_item` wire shape."""
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: Literal['unconditional', 'call', 'fallthrough', 'conditional', 'return'] = Field(alias='kind', description='Wire value `kind`.')
    label: str | None = Field(default=None, alias='label', description='Wire value `label`.')
    reference_type: Literal['call', 'fallthrough', 'return', 'jump'] = Field(alias='referenceType', description='Wire value `referenceType`.')
    source_address: str = Field(alias='sourceAddress', description='Wire value `sourceAddress`.')
    source_id: str = Field(alias='sourceId', description='Wire value `sourceId`.')
    source_instruction_kind: Literal['call', 'return', 'conditional-branch', 'unconditional-branch'] = Field(alias='sourceInstructionKind', description='Wire value `sourceInstructionKind`.')
    source_mnemonic: str | None = Field(default=None, alias='sourceMnemonic', description='Available when the source instruction is in the materialized Listing window.')
    source_position: int = Field(alias='sourcePosition', description='Wire value `sourcePosition`.')
    target_address: str = Field(alias='targetAddress', description='Wire value `targetAddress`.')
    target_id: str = Field(alias='targetId', description='Wire value `targetId`.')
    target_position: int = Field(alias='targetPosition', description='Wire value `targetPosition`.')

class ListingInfoParams(WireModel):
    """Typed DTO for the `listing_info_params` wire shape."""
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')

class ListingInfoResult(WireModel):
    """Typed DTO for the `listing_info_result` wire shape."""
    entry_count: int = Field(alias='entryCount', description='Wire value `entryCount`.')
    first_address: str = Field(alias='firstAddress', description='Wire value `firstAddress`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    last_address: str = Field(alias='lastAddress', description='Wire value `lastAddress`.')
    segments: list[ListingInfoResultSegmentsItem] = Field(alias='segments', description='Complete compact PE section catalog, available before any range page is loaded.')
    settings: ListingInfoResultSettings = Field(alias='settings', description='Wire value `settings`.')
    version: int = Field(alias='version', description='Wire value `version`.')

class ListingInfoResultSegmentsItem(WireModel):
    """Typed DTO for the `listing_info_result_segments_item` wire shape."""
    address: str = Field(alias='address', description='Start of the mapped PE region.')
    end_address: str = Field(alias='endAddress', description='Inclusive final address of the mapped PE region.')
    id: str = Field(alias='id', description='Stable identity shared with the corresponding segment-header row.')
    position: int = Field(alias='position', description="Canonical zero-based row position of this section's yellow header.")
    segment_end_position: int = Field(alias='segmentEndPosition', description='Inclusive final logical row position owned by this section.')
    segment_name: str = Field(alias='segmentName', description='PE region name shown in the listing.')

class ListingInfoResultSettings(WireModel):
    """Typed DTO for the `listing_info_result_settings` wire shape."""
    column_widths: ListingInfoResultSettingsColumnWidths = Field(alias='columnWidths', description='Wire value `columnWidths`.')
    max_p_code_lines: int = Field(alias='maxPCodeLines', description='Wire value `maxPCodeLines`.')
    show_addresses: Literal[False, True] = Field(alias='showAddresses', description='Wire value `showAddresses`.')
    show_bookmarks: Literal[False, True] = Field(alias='showBookmarks', description='Wire value `showBookmarks`.')
    show_breakpoints: Literal[False, True] = Field(alias='showBreakpoints', description='Wire value `showBreakpoints`.')
    show_data_types: Literal[False, True] = Field(alias='showDataTypes', description='Wire value `showDataTypes`.')
    show_eol_comments: Literal[False, True] = Field(alias='showEolComments', description='Wire value `showEolComments`.')
    show_function_headers: Literal[False, True] = Field(alias='showFunctionHeaders', description='Wire value `showFunctionHeaders`.')
    show_hex_bytes: Literal[False, True] = Field(alias='showHexBytes', description='Wire value `showHexBytes`.')
    show_jump_arrows: Literal[False, True] = Field(alias='showJumpArrows', description='Wire value `showJumpArrows`.')
    show_p_code: Literal[False, True] = Field(alias='showPCode', description='Wire value `showPCode`.')
    show_unknown_bytes: Literal[False, True] = Field(alias='showUnknownBytes', description='Expands unknown byte runs to one row per byte instead of one summary row per run.')
    show_x_refs: Literal[False, True] = Field(alias='showXRefs', description='Wire value `showXRefs`.')

class ListingInfoResultSettingsColumnWidths(WireModel):
    """Typed DTO for the `listing_info_result_settings_column_widths` wire shape."""
    address: int = Field(alias='address', description='Wire value `address`.')
    bytes: int = Field(alias='bytes', description='Wire value `bytes`.')
    code: int = Field(alias='code', description='Wire value `code`.')

class ListingRangeParams(WireModel):
    """Typed DTO for the `listing_range_params` wire shape."""
    count: int = Field(alias='count', description='Number of rows requested, bounded by the backend page limit.')
    debug_session_id: str | None = Field(default=None, alias='debugSessionId', description='Active stopped debugger session whose runtime bytes should overlay this page.')
    image_id: str = Field(alias='imageId', description='Image whose canonical listing positions define the requested page.')
    include_p_code: Literal[False, True] | None = Field(default=None, alias='includePCode', description='Includes derived P-Code in this bounded page without changing the project-wide display preference.')
    request_token: str | None = Field(default=None, alias='requestToken', description='Optional caller token retained for request correlation.')
    start_position: int = Field(alias='startPosition', description='Zero-based first row in the canonical listing document.')

class ListingRangeResult(WireModel):
    """Typed DTO for the `listing_range_result` wire shape."""
    debug_session_id: str | None = Field(default=None, alias='debugSessionId', description='Debugger session used for the runtime overlay, absent for a static page.')
    end_position: int = Field(alias='endPosition', description='Exclusive row position after the returned page.')
    entries: list[ListingRangeResultEntriesItemVariant1 | ListingRangeResultEntriesItemVariant2 | ListingRangeResultEntriesItemVariant3 | ListingRangeResultEntriesItemVariant4 | ListingRangeResultEntriesItemVariant5] = Field(alias='entries', description='Bounded rows, optionally re-decoded from the named debugger session.')
    image_id: str = Field(alias='imageId', description='Image whose canonical listing positions define this page.')
    start_position: int = Field(alias='startPosition', description='Zero-based first row returned by the backend.')
    version: int = Field(alias='version', description='Canonical listing revision used to produce this page.')

class ListingRangeResultEntriesItemVariant1(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_1` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    bookmark: ListingRangeResultEntriesItemVariant1Bookmark | None = Field(default=None, alias='bookmark', description='Wire value `bookmark`.')
    breakpoint: ListingRangeResultEntriesItemVariant1Breakpoint | None = Field(default=None, alias='breakpoint', description='Wire value `breakpoint`.')
    byte_length: int = Field(alias='byteLength', description='Wire value `byteLength`.')
    bytes: str = Field(alias='bytes', description='Wire value `bytes`.')
    covered_by_data_type: Literal[False, True] | None = Field(default=None, alias='coveredByDataType', description='True when this byte or symbol row is already rendered inside an expanded typed-data object.')
    eol_comment: str | None = Field(default=None, alias='eolComment', description='Wire value `eolComment`.')
    function: ListingRangeResultEntriesItemVariant1Function = Field(alias='function', description='Wire value `function`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    position: int = Field(alias='position', description='Wire value `position`.')
    region: Literal['CODE', 'DATA', 'RODATA', 'PADDING'] = Field(alias='region', description='Wire value `region`.')
    runtime_overlay: Literal[False, True] | None = Field(default=None, alias='runtimeOverlay', description='True when bytes and derived fields came from the selected stopped debugger session.')
    xref_count: int | None = Field(default=None, alias='xrefCount', description='Exact count, or a bounded lower bound when xrefCountIsLowerBound is true.')
    xref_count_is_lower_bound: Literal[False, True] | None = Field(default=None, alias='xrefCountIsLowerBound', description='True when the Listing preview intentionally avoids counting a high-fan-in address.')
    xrefs: list[ListingRangeResultEntriesItemVariant1FunctionXrefsItem] = Field(alias='xrefs', description='Wire value `xrefs`.')
    xrefs_truncated: Literal[False, True] | None = Field(default=None, alias='xrefsTruncated', description="True when the row's XREF list was capped to keep the virtualized row bounded.")
    zero_memory_fallback: Literal[False, True] | None = Field(default=None, alias='zeroMemoryFallback', description='True when zero VM instruction bytes caused the row to retain its offline PE decode.')

class ListingRangeResultEntriesItemVariant1Bookmark(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_1_bookmark` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    category: str | None = Field(default=None, alias='category', description='Source category retained from Ghidra or the analyzer that created the bookmark.')
    color: Literal['blue', 'green', 'yellow', 'red', 'purple'] = Field(alias='color', description='Wire value `color`.')
    comment: str = Field(alias='comment', description='Wire value `comment`.')
    entry_id: str = Field(alias='entryId', description='Wire value `entryId`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    last_modified: int | None = Field(default=None, alias='lastModified', description='Unix epoch milliseconds of the latest backend-recorded bookmark change.')
    name: str | None = Field(default=None, alias='name', description='Optional display label retained for imported and analyzer-generated bookmarks.')
    source: str | None = Field(default=None, alias='source', description='Producer identity such as `user`, `ghidra`, or `analysis`.')

class ListingRangeResultEntriesItemVariant1Breakpoint(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_1_breakpoint` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    enabled: Literal[False, True] = Field(alias='enabled', description='Wire value `enabled`.')
    entry_id: str = Field(alias='entryId', description='Wire value `entryId`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    last_modified: int | None = Field(default=None, alias='lastModified', description='Unix epoch milliseconds of the latest backend-recorded breakpoint change.')
    name: str | None = Field(default=None, alias='name', description='User-facing label indexed by Global Search.')
    one_shot: Literal[False, True] | None = Field(default=None, alias='oneShot', description='Removes the native code breakpoint automatically after its first hit.')

class ListingRangeResultEntriesItemVariant1Function(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_1_function` wire shape."""
    calling_convention: str = Field(alias='callingConvention', description='Wire value `callingConvention`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    locals: list[ListingRangeResultEntriesItemVariant1FunctionLocalsItem] = Field(alias='locals', description='Wire value `locals`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    parameters: list[ListingRangeResultEntriesItemVariant1FunctionParametersItem] = Field(alias='parameters', description='Wire value `parameters`.')
    return_type: str = Field(alias='returnType', description='Wire value `returnType`.')
    signature: str = Field(alias='signature', description='Wire value `signature`.')
    xref_count: int | None = Field(default=None, alias='xrefCount', description='Exact count, or a bounded lower bound when xrefCountIsLowerBound is true.')
    xref_count_is_lower_bound: Literal[False, True] | None = Field(default=None, alias='xrefCountIsLowerBound', description='True when the Listing preview intentionally avoids counting a high-fan-in entry address.')
    xrefs: list[ListingRangeResultEntriesItemVariant1FunctionXrefsItem] = Field(alias='xrefs', description='Wire value `xrefs`.')

class ListingRangeResultEntriesItemVariant1FunctionLocalsItem(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_1_function_locals_item` wire shape."""
    display_type: str = Field(alias='displayType', description='Wire value `displayType`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    storage: FunctionGetResultPrototypeParametersItemStorage = Field(alias='storage', description='Wire value `storage`.')

class ListingRangeResultEntriesItemVariant1FunctionParametersItem(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_1_function_parameters_item` wire shape."""
    display_type: str = Field(alias='displayType', description='Wire value `displayType`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    storage: FunctionGetResultPrototypeParametersItemStorage = Field(alias='storage', description='Wire value `storage`.')

class ListingRangeResultEntriesItemVariant1FunctionXrefsItem(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_1_function_xrefs_item` wire shape."""
    access: Literal['read', 'write', 'read_write', 'unspecified'] | None = Field(default=None, alias='access', description='Read/write meaning retained by the reference producer.')
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: Literal['external', 'parameter', 'data', 'stack', 'call', 'read', 'write', 'branch', 'read_write', 'scalar', 'indirection'] = Field(alias='kind', description='Compact Listing category retained for filtering and narrow display contexts.')
    label: str = Field(alias='label', description='Wire value `label`.')
    location_kind: Literal['external', 'register', 'memory', 'stack', 'offset_memory', 'shifted_memory'] | None = Field(default=None, alias='locationKind', description='Interpretation of the referenced location.')
    location_name: str | None = Field(default=None, alias='locationName', description='Register or external location name when address alone is insufficient.')
    offset: str | None = Field(default=None, alias='offset', description='Signed offset used by stack or offset-memory relations.')
    operand_index: int | None = Field(default=None, alias='operandIndex', description='Zero-based instruction operand index when the reference belongs to one operand.')
    primary: Literal[False, True] | None = Field(default=None, alias='primary', description='True when this is the preferred relation for its operand.')
    reference_kind: Literal['external', 'parameter', 'data', 'stack', 'read', 'write', 'read_write', 'scalar', 'indirection', 'fallthrough', 'conditional_jump', 'unconditional_jump', 'conditional_call', 'unconditional_call', 'computed_jump', 'computed_call', 'read_indirect', 'write_indirect', 'read_write_indirect', 'call_override_unconditional', 'jump_override_unconditional', 'callother_override_call', 'callother_override_jump', 'thunk', 'external_reference', 'conditional_computed_jump', 'conditional_computed_call', 'data_indirect'] | None = Field(default=None, alias='referenceKind', description='Full relationship kind used for exact filtering and a type badge.')
    shift: int | None = Field(default=None, alias='shift', description='Shift amount used by shifted-memory references.')
    source_address: str = Field(alias='sourceAddress', description='Wire value `sourceAddress`.')
    source_id: str = Field(alias='sourceId', description='Wire value `sourceId`.')
    source_type: Literal['default', 'analysis', 'imported', 'user_defined', 'ai'] | None = Field(default=None, alias='sourceType', description='Producer class that created the relationship.')
    target_address: str = Field(alias='targetAddress', description='Wire value `targetAddress`.')
    target_id: str = Field(alias='targetId', description='Wire value `targetId`.')

class ListingRangeResultEntriesItemVariant2(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_2` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    bookmark: ListingRangeResultEntriesItemVariant1Bookmark | None = Field(default=None, alias='bookmark', description='Wire value `bookmark`.')
    breakpoint: ListingRangeResultEntriesItemVariant1Breakpoint | None = Field(default=None, alias='breakpoint', description='Wire value `breakpoint`.')
    byte_length: int = Field(alias='byteLength', description='Wire value `byteLength`.')
    bytes: str = Field(alias='bytes', description='Wire value `bytes`.')
    covered_by_data_type: Literal[False, True] | None = Field(default=None, alias='coveredByDataType', description='True when this byte or symbol row is already rendered inside an expanded typed-data object.')
    end_address: str = Field(alias='endAddress', description="Inclusive final address reported by the PE loader's mapped-region projection.")
    eol_comment: str | None = Field(default=None, alias='eolComment', description='Wire value `eolComment`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: str = Field(alias='kind', description='Discriminator used to render an addressable mapped-region boundary.')
    position: int = Field(alias='position', description='Wire value `position`.')
    region: Literal['CODE', 'DATA', 'RODATA', 'PADDING'] = Field(alias='region', description='Wire value `region`.')
    runtime_overlay: Literal[False, True] | None = Field(default=None, alias='runtimeOverlay', description='True when bytes and derived fields came from the selected stopped debugger session.')
    segment_end_position: int = Field(alias='segmentEndPosition', description='Final logical row inside this segment, used to collapse its contents without changing canonical positions.')
    segment_name: str = Field(alias='segmentName', description='PE header or section name shown at the start of the region.')
    xref_count: int | None = Field(default=None, alias='xrefCount', description='Exact count, or a bounded lower bound when xrefCountIsLowerBound is true.')
    xref_count_is_lower_bound: Literal[False, True] | None = Field(default=None, alias='xrefCountIsLowerBound', description='True when the Listing preview intentionally avoids counting a high-fan-in address.')
    xrefs: list[ListingRangeResultEntriesItemVariant1FunctionXrefsItem] = Field(alias='xrefs', description='Wire value `xrefs`.')
    xrefs_truncated: Literal[False, True] | None = Field(default=None, alias='xrefsTruncated', description="True when the row's XREF list was capped to keep the virtualized row bounded.")
    zero_memory_fallback: Literal[False, True] | None = Field(default=None, alias='zeroMemoryFallback', description='True when zero VM instruction bytes caused the row to retain its offline PE decode.')

class ListingRangeResultEntriesItemVariant3(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_3` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    block_id: str = Field(alias='blockId', description='Wire value `blockId`.')
    bookmark: ListingRangeResultEntriesItemVariant1Bookmark | None = Field(default=None, alias='bookmark', description='Wire value `bookmark`.')
    branch_kind: Literal['unconditional', 'call', 'fallthrough', 'conditional', 'return'] | None = Field(default=None, alias='branchKind', description='Wire value `branchKind`.')
    branch_target: str | None = Field(default=None, alias='branchTarget', description='Wire value `branchTarget`.')
    breakpoint: ListingRangeResultEntriesItemVariant1Breakpoint | None = Field(default=None, alias='breakpoint', description='Wire value `breakpoint`.')
    byte_length: int = Field(alias='byteLength', description='Wire value `byteLength`.')
    bytes: str = Field(alias='bytes', description='Wire value `bytes`.')
    covered_by_data_type: Literal[False, True] | None = Field(default=None, alias='coveredByDataType', description='True when this byte or symbol row is already rendered inside an expanded typed-data object.')
    eol_comment: str | None = Field(default=None, alias='eolComment', description='Wire value `eolComment`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    is_block_entry: Literal[False, True] = Field(alias='isBlockEntry', description='Wire value `isBlockEntry`.')
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    mnemonic: str = Field(alias='mnemonic', description='Wire value `mnemonic`.')
    operands: str = Field(alias='operands', description='Wire value `operands`.')
    pcode: list[InstructionsGetResultInstructionsItemPcodeItem] = Field(alias='pcode', description='Wire value `pcode`.')
    position: int = Field(alias='position', description='Wire value `position`.')
    region: Literal['CODE', 'DATA', 'RODATA', 'PADDING'] = Field(alias='region', description='Wire value `region`.')
    registers: list[InstructionsGetResultInstructionsItemPcodeItemRegistersItem] = Field(alias='registers', description='Wire value `registers`.')
    runtime_overlay: Literal[False, True] | None = Field(default=None, alias='runtimeOverlay', description='True when bytes and derived fields came from the selected stopped debugger session.')
    xref_count: int | None = Field(default=None, alias='xrefCount', description='Exact count, or a bounded lower bound when xrefCountIsLowerBound is true.')
    xref_count_is_lower_bound: Literal[False, True] | None = Field(default=None, alias='xrefCountIsLowerBound', description='True when the Listing preview intentionally avoids counting a high-fan-in address.')
    xrefs: list[ListingRangeResultEntriesItemVariant1FunctionXrefsItem] = Field(alias='xrefs', description='Wire value `xrefs`.')
    xrefs_truncated: Literal[False, True] | None = Field(default=None, alias='xrefsTruncated', description="True when the row's XREF list was capped to keep the virtualized row bounded.")
    zero_memory_fallback: Literal[False, True] | None = Field(default=None, alias='zeroMemoryFallback', description='True when zero VM instruction bytes caused the row to retain its offline PE decode.')

class ListingRangeResultEntriesItemVariant4(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_4` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    bookmark: ListingRangeResultEntriesItemVariant1Bookmark | None = Field(default=None, alias='bookmark', description='Wire value `bookmark`.')
    breakpoint: ListingRangeResultEntriesItemVariant1Breakpoint | None = Field(default=None, alias='breakpoint', description='Wire value `breakpoint`.')
    byte_length: int = Field(alias='byteLength', description='Wire value `byteLength`.')
    bytes: str = Field(alias='bytes', description='Wire value `bytes`.')
    children: list[ListingRangeResultEntriesItemVariant4ChildrenItem] = Field(alias='children', description='Fields available when the current type is an aggregate.')
    children_truncated: Literal[False, True] | None = Field(default=None, alias='childrenTruncated', description='True when the bounded listing tree omitted additional fields or array elements.')
    covered_by_data_type: Literal[False, True] | None = Field(default=None, alias='coveredByDataType', description='True when this byte or symbol row is already rendered inside an expanded typed-data object.')
    data_type_element_count: int | None = Field(default=None, alias='dataTypeElementCount', description='Declared element count, present for array-typed roots.')
    data_type_id: str | None = Field(default=None, alias='dataTypeId', description='Canonical type identity when resolved; absent for untyped address-backed values.')
    data_type_kind: Literal['string', 'unknown', 'primitive', 'struct', 'enum', 'typedef', 'pointer', 'array', 'function-signature'] = Field(alias='dataTypeKind', description='Canonical type category, or unknown when the selected data object has no resolved type.')
    data_type_name: str = Field(alias='dataTypeName', description='Human-readable type spelling shown in the listing.')
    eol_comment: str | None = Field(default=None, alias='eolComment', description='Wire value `eolComment`.')
    expandable: Literal[False, True] = Field(alias='expandable', description='Whether the row can be expanded to reveal nested fields.')
    global_id: str | None = Field(default=None, alias='globalId', description="Stable generated-source identity used to open this global's exact header declaration.")
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    position: int = Field(alias='position', description='Wire value `position`.')
    region: Literal['CODE', 'DATA', 'RODATA', 'PADDING'] = Field(alias='region', description='Wire value `region`.')
    runtime_overlay: Literal[False, True] | None = Field(default=None, alias='runtimeOverlay', description='True when bytes and derived fields came from the selected stopped debugger session.')
    runtime_value: str | None = Field(default=None, alias='runtimeValue', description='Current runtime value, present only for a session-scoped listing response.')
    symbol_name: str | None = Field(default=None, alias='symbolName', description='Canonical symbol name for a global or label-backed data object, when available.')
    value: str = Field(alias='value', description='Static or analysis-derived value retained when no debugger overlay is active.')
    xref_count: int | None = Field(default=None, alias='xrefCount', description='Exact count, or a bounded lower bound when xrefCountIsLowerBound is true.')
    xref_count_is_lower_bound: Literal[False, True] | None = Field(default=None, alias='xrefCountIsLowerBound', description='True when the Listing preview intentionally avoids counting a high-fan-in address.')
    xrefs: list[ListingRangeResultEntriesItemVariant1FunctionXrefsItem] = Field(alias='xrefs', description='Wire value `xrefs`.')
    xrefs_truncated: Literal[False, True] | None = Field(default=None, alias='xrefsTruncated', description="True when the row's XREF list was capped to keep the virtualized row bounded.")
    zero_memory_fallback: Literal[False, True] | None = Field(default=None, alias='zeroMemoryFallback', description='True when zero VM instruction bytes caused the row to retain its offline PE decode.')

class ListingRangeResultEntriesItemVariant4ChildrenItem(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_4_children_item` wire shape."""
    bytes: str = Field(alias='bytes', description='Current field bytes, including a debugger overlay when present.')
    children: list[ListingRangeResultEntriesItemVariant4ChildrenItem] = Field(alias='children', description='Nested fields for aggregate members.')
    children_truncated: Literal[False, True] | None = Field(default=None, alias='childrenTruncated', description='True when depth, array-element, or page budgets omitted descendants from this field.')
    comment: str | None = Field(default=None, alias='comment', description='User or analyzer comment attached to this field in its canonical type descriptor.')
    id: str = Field(alias='id', description='Stable identity used by expansion and field-level selection.')
    name: str = Field(alias='name', description='Source name used to identify this field in the containing value.')
    offset: int = Field(alias='offset', description='Byte offset from the containing object start.')
    runtime_value: str | None = Field(default=None, alias='runtimeValue', description='Current runtime value, present only for a session-scoped listing response.')
    type_id: str = Field(alias='typeId', description='Canonical data type assigned to the field.')
    type_name: str = Field(alias='typeName', description='Human-readable data type spelling used by the listing.')
    value: str = Field(alias='value', description='Static or last materialized field value.')

class ListingRangeResultEntriesItemVariant5(WireModel):
    """Typed DTO for the `listing_range_result_entries_item_variant_5` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    bookmark: ListingRangeResultEntriesItemVariant1Bookmark | None = Field(default=None, alias='bookmark', description='Wire value `bookmark`.')
    breakpoint: ListingRangeResultEntriesItemVariant1Breakpoint | None = Field(default=None, alias='breakpoint', description='Wire value `breakpoint`.')
    byte_length: int = Field(alias='byteLength', description='Wire value `byteLength`.')
    bytes: str = Field(alias='bytes', description='Wire value `bytes`.')
    covered_by_data_type: Literal[False, True] | None = Field(default=None, alias='coveredByDataType', description='True when this byte or symbol row is already rendered inside an expanded typed-data object.')
    eol_comment: str | None = Field(default=None, alias='eolComment', description='Wire value `eolComment`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    position: int = Field(alias='position', description='Wire value `position`.')
    region: Literal['CODE', 'DATA', 'RODATA', 'PADDING'] = Field(alias='region', description='Wire value `region`.')
    runtime_overlay: Literal[False, True] | None = Field(default=None, alias='runtimeOverlay', description='True when bytes and derived fields came from the selected stopped debugger session.')
    value: str = Field(alias='value', description='Wire value `value`.')
    xref_count: int | None = Field(default=None, alias='xrefCount', description='Exact count, or a bounded lower bound when xrefCountIsLowerBound is true.')
    xref_count_is_lower_bound: Literal[False, True] | None = Field(default=None, alias='xrefCountIsLowerBound', description='True when the Listing preview intentionally avoids counting a high-fan-in address.')
    xrefs: list[ListingRangeResultEntriesItemVariant1FunctionXrefsItem] = Field(alias='xrefs', description='Wire value `xrefs`.')
    xrefs_truncated: Literal[False, True] | None = Field(default=None, alias='xrefsTruncated', description="True when the row's XREF list was capped to keep the virtualized row bounded.")
    zero_memory_fallback: Literal[False, True] | None = Field(default=None, alias='zeroMemoryFallback', description='True when zero VM instruction bytes caused the row to retain its offline PE decode.')

class ListingResolvePositionParams(WireModel):
    """Typed DTO for the `listing_resolve_position_params` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')

class ListingResolvePositionResult(WireModel):
    """Typed DTO for the `listing_resolve_position_result` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    entry_id: str = Field(alias='entryId', description='Wire value `entryId`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    position: int = Field(alias='position', description='Wire value `position`.')

class ListingResolvePositionsParams(WireModel):
    """Typed DTO for the `listing_resolve_positions_params` wire shape."""
    addresses: list[str] = Field(alias='addresses', description='Ordered input addresses; the backend accepts at most 512 per request.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')

class ListingResolvePositionsResult(WireModel):
    """Typed DTO for the `listing_resolve_positions_result` wire shape."""
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    positions: list[ListingResolvePositionsResultPositionsItem] = Field(alias='positions', description='Wire value `positions`.')

class ListingResolvePositionsResultPositionsItem(WireModel):
    """Typed DTO for the `listing_resolve_positions_result_positions_item` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    position: None | int = Field(alias='position', description='Wire value `position`.')

class ListingXrefsParams(WireModel):
    """Typed DTO for the `listing_xrefs_params` wire shape."""
    address: str = Field(alias='address', description='Canonical destination address represented by the Listing row.')
    image_id: str = Field(alias='imageId', description='Image whose committed reference index is queried.')
    limit: int = Field(alias='limit', description='Maximum references requested; the backend caps the page at 64 rows.')
    offset: int = Field(alias='offset', description='Zero-based reference offset in stable reference identity order.')

class ListingXrefsResult(WireModel):
    """Typed DTO for the `listing_xrefs_result` wire shape."""
    address: str = Field(alias='address', description='Canonical destination address queried.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Whether a subsequent page contains more references.')
    image_id: str = Field(alias='imageId', description='Image whose committed reference index supplied the page.')
    next_offset: int = Field(alias='nextOffset', description='Offset to supply when requesting the next page.')
    offset: int = Field(alias='offset', description='Zero-based offset of the first returned reference.')
    references: list[ListingRangeResultEntriesItemVariant1FunctionXrefsItem] = Field(alias='references', description='Bounded typed references originating at other source addresses.')
    total_count: int = Field(alias='totalCount', description='Total references indexed for this destination.')
    version: int = Field(alias='version', description='Canonical listing revision used for the query.')

class NotificationsNextParams(WireModel):
    """Typed DTO for the `notifications_next_params` wire shape."""
    after_sequence: str | None = Field(default=None, alias='afterSequence', description='Wire value `afterSequence`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    wait_ms: int | None = Field(default=None, alias='waitMs', description='Wire value `waitMs`.')

class NotificationsNextResult(WireModel):
    """Typed DTO for the `notifications_next_result` wire shape."""
    events: list[NotificationsNextResultEventsItemVariant1 | NotificationsNextResultEventsItemVariant2 | NotificationsNextResultEventsItemVariant3 | NotificationsNextResultEventsItemVariant4 | NotificationsNextResultEventsItemVariant5] = Field(alias='events', description='Notifications newer than the requested cursor, each with its own monotonic sequence.')
    gap: Literal[False, True] = Field(alias='gap', description='Whether the requested cursor fell behind an evicted or oversized notification.')
    next_sequence: str = Field(alias='nextSequence', description='Cursor to use in the next request; remains unchanged when the page is empty.')
    oldest_available_sequence: str = Field(alias='oldestAvailableSequence', description='Oldest sequence currently retained by the runtime instance.')
    timed_out: Literal[False, True] = Field(alias='timedOut', description='Whether the server-side wait completed without receiving a newer event.')

class NotificationsNextResultEventsItemVariant1(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_1` wire shape."""
    method: str = Field(alias='method', description='Wire value `method`.')
    params: NotificationsNextResultEventsItemVariant1Params = Field(alias='params', description='Wire value `params`.')
    sequence: str = Field(alias='sequence', description='Wire value `sequence`.')

class NotificationsNextResultEventsItemVariant1Params(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_1_params` wire shape."""
    changed_files: list[str] = Field(alias='changedFiles', description='Wire value `changedFiles`.')
    invalidated_files: list[str] = Field(alias='invalidatedFiles', description='Wire value `invalidatedFiles`.')
    publication_pending: Literal[False, True] | None = Field(default=None, alias='publicationPending', description='True when the exact generated file invalidation is queued for background publication.')
    removed_files: list[str] = Field(alias='removedFiles', description='Wire value `removedFiles`.')
    source_version: int = Field(alias='sourceVersion', description='Wire value `sourceVersion`.')

class NotificationsNextResultEventsItemVariant2(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_2` wire shape."""
    method: str = Field(alias='method', description='Wire value `method`.')
    params: NotificationsNextResultEventsItemVariant2Params = Field(alias='params', description='Wire value `params`.')
    sequence: str = Field(alias='sequence', description='Wire value `sequence`.')

class NotificationsNextResultEventsItemVariant2Params(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_2_params` wire shape."""
    method: Literal['programAnalysis/build', 'programAnalysis/status', 'programAnalysis/dfg/functions', 'programAnalysis/dfg/functionForId', 'programAnalysis/dfg/functionSummary', 'programAnalysis/dfg/functionPage', 'programAnalysis/dfg/valueFlowPage', 'programAnalysis/dfg/valueFlowReleaseCursor', 'programSemantics/functionGroups', 'programSemantics/nodeViews', 'programSemantics/group', 'programSemantics/context', 'programSemantics/frontiers', 'programSemantics/groupFields', 'programSemantics/fieldEvidence', 'programSemantics/groupRelations', 'programSemantics/relations', 'programSemantics/proofs', 'programSemantics/explain', 'programSemantics/dispatch', 'programSemantics/tags', 'notifications/next', 'debug/capabilities', 'debug/processes', 'debug/sessions', 'debug/launch', 'debug/pcodeSnapshot/launch', 'pcodeSnapshot/test', 'debug/attach', 'debug/trace/open', 'debug/session/close', 'debug/session/library/load', 'debug/session/state', 'debug/session/threads', 'debug/session/thread/select', 'debug/session/registers', 'debug/session/stackTrace', 'debug/session/source/resolve', 'debug/session/frame/variables', 'debug/session/frame/evaluate', 'debug/session/memory/regions', 'debug/session/memory/read', 'debug/session/memory/write', 'debug/session/modules', 'debug/session/symbol/resolve', 'debug/session/events', 'debug/session/continue', 'debug/session/pause', 'debug/session/step', 'debug/session/stepLine', 'debug/session/breakpoints', 'debug/session/breakpoints/set', 'debug/session/breakpoint/enable', 'debug/session/breakpoint/remove', 'debug/session/watchpoints', 'debug/session/watchpoint/add', 'debug/session/watchpoint/enable', 'debug/session/watchpoint/remove', 'debug/session/trace/info', 'debug/session/trace/position', 'debug/session/trace/seek', 'debug/session/trace/step', 'debug/session/trace/continue', 'debug/session/trace/watchpoint', 'workspace/initialize', 'workspace/load', 'project/status', 'project/create', 'project/migrationFormats', 'project/migrate', 'project/close', 'analysis/catalog', 'analysis/start', 'events/facets', 'events/list', 'events/get', 'function/get', 'function/reports/generate', 'function/prototype/set', 'function/prototype/search', 'function/resolveAddress', 'cfg/get', 'highPcode/get', 'instructions/get', 'decompiler/get', 'instruction/delete', 'instruction/override', 'listing/info', 'listing/range', 'listing/data/setType', 'listing/resolvePosition', 'listing/resolvePositions', 'listing/edges', 'listing/xrefs', 'listing/bookmarks', 'listing/bookmark/get', 'listing/bookmark/create', 'listing/bookmark/update', 'listing/bookmark/delete', 'listing/breakpoints', 'listing/breakpoint/set', 'listing/settings/get', 'listing/settings/set', 'source/tree', 'source/tree/status', 'source/file/search', 'source/file/get', 'source/file/layout/set', 'source/entity/location/set', 'source/collectStructureMethods', 'global/get', 'source/map', 'source/resolveAddress', 'source/resolveSymbol', 'source/renameSymbol', 'source/renameNamespace', 'source/setSymbolType', 'source/setEnumValue', 'source/setBitFieldSize', 'source/setComment', 'source/refreshEntity', 'types/get', 'types/reports/generate', 'type/get', 'type/create', 'type/update', 'type/delete', 'type/impact', 'search/global', 'search/delete', 'function/dependencies', 'function/dependents', 'source/dependents', 'taskQueue/status', 'taskQueue/startDecompileAll', 'taskQueue/control', 'taskQueue/runs', 'taskQueue/enqueueFunctions', 'taskQueue/list', 'symbol/references', 'traceRecorder/providers', 'traceRecorder/targets', 'traceRecorder/processes', 'traceRecorder/validate', 'traceRecorder/start', 'traceRecorder/stop', 'traceRecorder/status', 'traceAnalysis/collect', 'traceAnalysis/executePlan', 'traceAnalysis/task', 'traceTestSnapshot/create', 'traceTestSnapshot/createAll', 'runtimePatch/editFunction', 'runtimePatch/createTests'] = Field(alias='method', description='Wire value `method`.')
    operation_id: str = Field(alias='operationId', description='Wire value `operationId`.')
    trace_id: str | None = Field(default=None, alias='traceId', description='Wire value `traceId`.')

class NotificationsNextResultEventsItemVariant3(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_3` wire shape."""
    method: str = Field(alias='method', description='Wire value `method`.')
    params: NotificationsNextResultEventsItemVariant3ParamsVariant1 | NotificationsNextResultEventsItemVariant3ParamsVariant2 | NotificationsNextResultEventsItemVariant3ParamsVariant3 = Field(alias='params', description='Wire value `params`.')
    sequence: str = Field(alias='sequence', description='Wire value `sequence`.')

class NotificationsNextResultEventsItemVariant3ParamsVariant1(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_3_params_variant_1` wire shape."""
    operation: str = Field(alias='operation', description='Wire value `operation`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    stop_reason: NotificationsNextResultEventsItemVariant3ParamsVariant1StopReason = Field(alias='stopReason', description='Wire value `stopReason`.')
    success: bool = Field(alias='success', description='Wire value `success`.')

class NotificationsNextResultEventsItemVariant3ParamsVariant1StopReason(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_3_params_variant_1_stop_reason` wire shape."""
    breakpoint_id: int | None = Field(default=None, alias='breakpointId', description='Wire value `breakpointId`.')
    description: str = Field(alias='description', description='Wire value `description`.')
    exception: NotificationsNextResultEventsItemVariant3ParamsVariant1StopReasonException | None = Field(default=None, alias='exception', description='Wire value `exception`.')
    kind: Literal['unknown', 'initialStop', 'breakpoint', 'watchpoint', 'exception', 'pause', 'stepComplete', 'threadEvent', 'processExit', 'moduleEvent'] = Field(alias='kind', description='Wire value `kind`.')
    thread_id: str | None = Field(default=None, alias='threadId', description='Wire value `threadId`.')
    watchpoint_id: int | None = Field(default=None, alias='watchpointId', description='Wire value `watchpointId`.')

class NotificationsNextResultEventsItemVariant3ParamsVariant1StopReasonException(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_3_params_variant_1_stop_reason_exception` wire shape."""
    code: int = Field(alias='code', description='Wire value `code`.')
    description: str = Field(alias='description', description='Wire value `description`.')
    first_chance: Literal[False, True] = Field(alias='firstChance', description='Wire value `firstChance`.')
    location: str = Field(alias='location', description='Wire value `location`.')

class NotificationsNextResultEventsItemVariant3ParamsVariant2(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_3_params_variant_2` wire shape."""
    diagnostic_code: Literal[0, 2, 8, 10, 4, 1, 3, 5, 6, 7, 9, 11, 12, 13, 14, 15] = Field(alias='diagnosticCode', description='Wire value `diagnosticCode`.')
    message: str = Field(alias='message', description='Wire value `message`.')
    operation: str = Field(alias='operation', description='Wire value `operation`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    success: bool = Field(alias='success', description='Wire value `success`.')

class NotificationsNextResultEventsItemVariant3ParamsVariant3(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_3_params_variant_3` wire shape."""
    event: NotificationsNextResultEventsItemVariant3ParamsVariant3Event = Field(alias='event', description='Wire value `event`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class NotificationsNextResultEventsItemVariant3ParamsVariant3Event(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_3_params_variant_3_event` wire shape."""
    kind: Literal['exception', 'processOutput', 'processCreated', 'processExited', 'threadCreated', 'threadExited', 'moduleLoaded', 'moduleUnloaded', 'breakpointHit', 'watchpointHit', 'executionStopped'] = Field(alias='kind', description='Wire value `kind`.')
    sequence: str = Field(alias='sequence', description='Wire value `sequence`.')
    stream: Literal['stdout', 'stderr'] | None = Field(default=None, alias='stream', description='Identifies stdout or stderr when kind is `processOutput`.')
    text: str | None = Field(default=None, alias='text', description='Contains one UTF-8 output chunk when kind is `processOutput`.')

class NotificationsNextResultEventsItemVariant4(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_4` wire shape."""
    method: str = Field(alias='method', description='Wire value `method`.')
    params: NotificationsNextResultEventsItemVariant4Params = Field(alias='params', description='Wire value `params`.')
    sequence: str = Field(alias='sequence', description='Wire value `sequence`.')

class NotificationsNextResultEventsItemVariant4Params(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_4_params` wire shape."""
    active_analyzer_id: str | None = Field(default=None, alias='activeAnalyzerId', description='Stable native analyzer identity for the currently executing row, when one is active.')
    analyzers: list[NotificationsNextResultEventsItemVariant4ParamsAnalyzersItem] = Field(alias='analyzers', description='Complete, bounded ledger of registered native analyzers and their latest states.')
    completed_analyzer_count: int = Field(alias='completedAnalyzerCount', description='Number of enabled unique analyzers that completed at least one invocation.')
    elapsed_microseconds: int = Field(alias='elapsedMicroseconds', description='Total steady-clock time since analysis/start entered the native RPC service, in microseconds.')
    last_completed_analyzer_id: str | None = Field(default=None, alias='lastCompletedAnalyzerId', description='Stable native analyzer identity whose latest invocation just completed successfully.')
    message: str = Field(alias='message', description='Short user-facing description of the current backend work.')
    operation_id: str = Field(alias='operationId', description='Correlates this snapshot with the analysis/start request and extension operation trace.')
    phase: Literal['completed', 'failed', 'running', 'preparing', 'finalizing'] = Field(alias='phase', description='Coarse backend lifecycle phase; completion is set only after analysis/start succeeds.')
    sequence: int = Field(alias='sequence', description='Monotonic update number scoped to one analysis request.')
    stage: str = Field(alias='stage', description='Stable machine-readable identifier for the backend substage.')
    total_analyzer_count: int = Field(alias='totalAnalyzerCount', description='Number of unique analyzers enabled by the effective profile.')

class NotificationsNextResultEventsItemVariant4ParamsAnalyzersItem(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_4_params_analyzers_item` wire shape."""
    detail: str | None = Field(default=None, alias='detail', description='Optional bounded explanation for a skipped or failed row.')
    elapsed_microseconds: int = Field(alias='elapsedMicroseconds', description="Sum of time spent in the analyzer's callbacks, in steady-clock microseconds.")
    emitted_event_count: int = Field(alias='emittedEventCount', description='Number of state-change event records emitted across every invocation.')
    entity_delta: NotificationsNextResultEventsItemVariant4ParamsAnalyzersItemEntityDelta = Field(alias='entityDelta', description='Sparse signed changes to distinct backend artifact collections; positive means growth.')
    id: str = Field(alias='id', description='Stable analyzer descriptor identity scoped to the native analyzer registry.')
    input_address_count: int = Field(alias='inputAddressCount', description='Sum of distinct input addresses per invocation; addresses may recur in other analyzer rows or runs.')
    input_event_count: int = Field(alias='inputEventCount', description='Number of coalesced event records consumed across every invocation.')
    invocation_count: int = Field(alias='invocationCount', description='Number of event batches dispatched to this analyzer during the current run.')
    name: str = Field(alias='name', description='Human-readable native analyzer name shown in the progress monitor.')
    state: Literal['completed', 'skipped', 'disabled', 'failed', 'pending', 'running'] = Field(alias='state', description='Latest real scheduler outcome; running work has no determinate fraction unless supplied by a future backend.')

class NotificationsNextResultEventsItemVariant4ParamsAnalyzersItemEntityDelta(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_4_params_analyzers_item_entity_delta` wire shape."""
    address_tables: int | None = Field(default=None, alias='addressTables', description='Net number of address-table records added or removed.')
    bookmarks: int | None = Field(default=None, alias='bookmarks', description='Net number of bookmark records added or removed.')
    constants: int | None = Field(default=None, alias='constants', description='Net number of constant facts added or removed.')
    data_archives: int | None = Field(default=None, alias='dataArchives', description='Net number of data-archive records added or removed.')
    data_items: int | None = Field(default=None, alias='dataItems', description='Net number of data records added or removed.')
    embedded_media: int | None = Field(default=None, alias='embeddedMedia', description='Net number of embedded-media records added or removed.')
    external_entries: int | None = Field(default=None, alias='externalEntries', description='Net number of external-entry records added or removed.')
    function_start_candidates: int | None = Field(default=None, alias='functionStartCandidates', description='Net number of function-start candidate records added or removed.')
    functions: int | None = Field(default=None, alias='functions', description='Net number of discovered function records added or removed.')
    instructions: int | None = Field(default=None, alias='instructions', description='Net number of decoded instruction records added or removed.')
    pdb_symbols: int | None = Field(default=None, alias='pdbSymbols', description='Net number of imported PDB symbol records added or removed.')
    pdb_types: int | None = Field(default=None, alias='pdbTypes', description='Net number of imported PDB type records added or removed.')
    references: int | None = Field(default=None, alias='references', description='Net number of reference records added or removed.')
    stack_variables: int | None = Field(default=None, alias='stackVariables', description='Net number of stack-variable facts added or removed.')
    strings: int | None = Field(default=None, alias='strings', description='Net number of recovered string records added or removed.')
    symbols: int | None = Field(default=None, alias='symbols', description='Net number of symbol records added or removed.')

class NotificationsNextResultEventsItemVariant5(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_5` wire shape."""
    method: str = Field(alias='method', description='Wire value `method`.')
    params: NotificationsNextResultEventsItemVariant5Params = Field(alias='params', description='Wire value `params`.')
    sequence: str = Field(alias='sequence', description='Wire value `sequence`.')

class NotificationsNextResultEventsItemVariant5Params(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_5_params` wire shape."""
    active_kind: str = Field(alias='activeKind', description='Stable entity family key currently active, or an empty string between stages.')
    completed_work: int = Field(alias='completedWork', description='Completed work units across extraction and persistence stages.')
    entities: list[NotificationsNextResultEventsItemVariant5ParamsEntitiesItem] = Field(alias='entities', description='Current full list of entity families and their counters.')
    message: str = Field(alias='message', description='Short user-facing description of current work or its terminal outcome.')
    operation_id: str = Field(alias='operationId', description='Backend operation identity used for request correlation and telemetry.')
    percent: None | int = Field(alias='percent', description='Overall percent in the 0–100 range, or null until the backend knows the total.')
    phase: str = Field(alias='phase', description='Current migration stage, including terminal `complete` and `failed` values.')
    projection_entities: list[NotificationsNextResultEventsItemVariant5ParamsEntitiesItem] = Field(alias='projectionEntities', description='Separate per-family counters for records committed to events.log and the SQLite projection.')
    sequence: int = Field(alias='sequence', description='Monotonic update number scoped to this migration.')
    total_work: int = Field(alias='totalWork', description='Total work units across all progress stages; zero means indeterminate.')

class NotificationsNextResultEventsItemVariant5ParamsEntitiesItem(WireModel):
    """Typed DTO for the `notifications_next_result_events_item_variant_5_params_entities_item` wire shape."""
    complete: Literal[False, True] = Field(alias='complete', description='Whether extraction or persistence has reached this family’s terminal state.')
    completed: int = Field(alias='completed', description='Records already processed in this family.')
    display_name: str = Field(alias='displayName', description='Human-readable row title for the progress ledger.')
    kind: str = Field(alias='kind', description='Stable provider-neutral entity family key.')
    total: int = Field(alias='total', description='Expected records for this family, or zero when the provider could not determine a count.')

class PcodeSnapshotTestParams(WireModel):
    """Typed DTO for the `pcode_snapshot_test_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Generated function whose snapshot supplies the initial VM state and captured oracle.')
    snapshot_path: str = Field(alias='snapshotPath', description='Canonical project snapshot path validated against the function identity and schema.')

class PcodeSnapshotTestResult2(WireModel):
    """Typed DTO for the `pcode_snapshot_test_result_2` wire shape."""
    mismatch_count: int = Field(alias='mismatchCount', description='Number of independent expectation failures.')
    mismatches: list[str] = Field(alias='mismatches', description='Sanitized mismatch descriptions without captured binary contents.')
    operations_executed: int = Field(alias='operationsExecuted', description='P-Code operation count consumed by the isolated run.')
    passed: Literal[False, True] = Field(alias='passed', description='Whether all supported register and captured-memory expectations matched.')
    warning_count: int = Field(alias='warningCount', description='Undefined guest-memory read warnings produced while executing.')

class ProgramAnalysisBuildParams(WireModel):
    """Typed DTO for the `program_analysis_build_params` wire shape."""
    products: list[Literal['global_dfg', 'program_semantic_model']] | None = Field(default=None, alias='products', description='Wire value `products`.')

class ProgramAnalysisBuildResult(WireModel):
    """Typed DTO for the `program_analysis_build_result` wire shape."""
    coalesced: Literal[False, True] = Field(alias='coalesced', description='Wire value `coalesced`.')
    new_run: Literal[False, True] = Field(alias='newRun', description='Wire value `newRun`.')
    products: list[Literal['global_dfg', 'program_semantic_model']] = Field(alias='products', description='Wire value `products`.')
    task_id: int = Field(alias='taskId', description='Wire value `taskId`.')

class ProgramAnalysisDfgFunctionForIdParams(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_for_id_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    generation_id: str = Field(alias='generationId', description='Wire value `generationId`.')

class ProgramAnalysisDfgFunctionForIdResult(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_for_id_result` wire shape."""
    availability: Literal['built', 'external', 'unavailable'] = Field(alias='availability', description='Whether the local body has a graph, is external, or is unavailable.')
    entry_address: str = Field(alias='entryAddress', description='Canonical entry address for display.')
    frontier_reason: str = Field(alias='frontierReason', description='Explicit reason when no local graph body was produced.')
    function_id: str = Field(alias='functionId', description='Project function ID used to request the indexed point lookup.')
    function_key: str = Field(alias='functionKey', description='Stable project function identity plus its address-space entry point.')
    graph_revision: int = Field(alias='graphRevision', description='Immutable graph-body revision, zero for functions without a local graph.')
    name: str = Field(alias='name', description='Human-readable function name from the current project identity row.')
    source_body_revision: int = Field(alias='sourceBodyRevision', description='Revision of the durable Low P-code body used to build the graph.')

class ProgramAnalysisDfgFunctionPageParams(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_page_params` wire shape."""
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    generation_id: str = Field(alias='generationId', description='Wire value `generationId`.')
    offset: int | None = Field(default=None, alias='offset', description='Wire value `offset`.')
    page_size: int | None = Field(default=None, alias='pageSize', description='Wire value `pageSize`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    section: Literal['values', 'blocks', 'cfgEdges', 'operations', 'memoryAccesses', 'callBoundaries'] = Field(alias='section', description='Wire value `section`.')

class ProgramAnalysisDfgFunctionPageResult(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_page_result` wire shape."""
    function_key: str = Field(alias='functionKey', description='Stable function identity within that generation.')
    generation_id: str = Field(alias='generationId', description='Selected immutable DFG generation.')
    graph_revision: int = Field(alias='graphRevision', description='Revision of the exact local graph body.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='True when another page remains.')
    next_offset: None | int = Field(alias='nextOffset', description='Next inclusive row index, or null when exhausted.')
    offset: int = Field(alias='offset', description='Inclusive index of the first row in this response.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    rows: list[ProgramAnalysisDfgFunctionPageResultRowsItemVariant1 | ProgramAnalysisDfgFunctionPageResultRowsItemVariant2 | ProgramAnalysisDfgFunctionPageResultRowsItemVariant3 | ProgramAnalysisDfgFunctionPageResultRowsItemVariant4 | ProgramAnalysisDfgFunctionPageResultRowsItemVariant5 | ProgramAnalysisDfgFunctionPageResultRowsItemVariant6] = Field(alias='rows', description='Bounded row slice in canonical order.')
    section: Literal['values', 'blocks', 'cfgEdges', 'operations', 'memoryAccesses', 'callBoundaries'] = Field(alias='section', description='Section selected by the request.')
    total: int = Field(alias='total', description='Total row count in the selected graph section.')

class ProgramAnalysisDfgFunctionPageResultRowsItemVariant1(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_page_result_rows_item_variant_1` wire shape."""
    id: int = Field(alias='id', description='Stable basic block identity within the selected function revision.')
    instruction_count: int = Field(alias='instructionCount', description='Number of original machine instructions in this block.')
    loop_header: Literal[False, True] = Field(alias='loopHeader', description='True when the block is a loop header.')
    operation_ids: list[int] = Field(alias='operationIds', description='Ordered Low P-code operation IDs owned by this block.')
    predecessor_edge_ids: list[int] = Field(alias='predecessorEdgeIds', description='Exact incoming CFG edge IDs, preserving parallel routes.')
    successor_edge_ids: list[int] = Field(alias='successorEdgeIds', description='Exact outgoing CFG edge IDs.')

class ProgramAnalysisDfgFunctionPageResultRowsItemVariant2(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_page_result_rows_item_variant_2` wire shape."""
    back_edge: Literal[False, True] = Field(alias='backEdge', description='True when the destination is earlier in canonical block order.')
    case_value: None | int = Field(alias='caseValue', description='Switch case value, when known.')
    destination_block: None | int = Field(alias='destinationBlock', description='Known destination block, or null for an unresolved/out-of-function target.')
    external_target: None | str = Field(alias='externalTarget', description='Known external address for an edge with no local destination.')
    guard: str = Field(alias='guard', description='Bounded readable edge guard or unknown marker.')
    id: int = Field(alias='id', description='Stable edge occurrence ID.')
    incoming_ordinal: None | int = Field(alias='incomingOrdinal', description='Incoming edge slot on a local destination.')
    outgoing_ordinal: int = Field(alias='outgoingOrdinal', description='Outgoing edge slot within the source block.')
    predicate: Literal['unknown', 'unconditional', 'branch_taken', 'branch_not_taken', 'switch_case', 'switch_default'] = Field(alias='predicate', description='Branch/switch interpretation retained by the decoder.')
    source_block: int = Field(alias='sourceBlock', description='Source block identity.')
    transfer_kind: Literal['normal', 'exceptional', 'non_returning'] = Field(alias='transferKind', description='Exceptional, non-returning, or normal control transfer semantics.')

class ProgramAnalysisDfgFunctionPageResultRowsItemVariant3(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_page_result_rows_item_variant_3` wire shape."""
    address: str = Field(alias='address', description='Machine instruction address that emitted this operation.')
    block_id: int = Field(alias='blockId', description='Owning basic block ID.')
    id: int = Field(alias='id', description='Stable operation identity.')
    inputs: list[int] = Field(alias='inputs', description='Ordered consumed SSA value IDs.')
    memory_access_id: None | int = Field(alias='memoryAccessId', description='Linked LOAD/STORE memory access ID, if present.')
    opcode: str = Field(alias='opcode', description='Readable Low P-code mnemonic.')
    output: None | int = Field(alias='output', description='Output SSA value ID, if present.')
    pcode_ordinal: int = Field(alias='pcodeOrdinal', description="Position within the instruction's Low P-code sequence.")
    synthetic: Literal[False, True] = Field(alias='synthetic', description='True for a synthetic operation preserving an architectural effect.')

class ProgramAnalysisDfgFunctionPageResultRowsItemVariant4(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_page_result_rows_item_variant_4` wire shape."""
    call_site_id: None | str = Field(alias='callSiteId', description='Call-site identity for a symbolic call effect.')
    constant_value: None | int = Field(alias='constantValue', description='Unsigned decimal constant bit-vector, when this is a literal.')
    defining_operation: None | int = Field(alias='definingOperation', description='Defining operation ID, absent for constants and implicit entry values.')
    id: int = Field(alias='id', description='Stable value identity.')
    inputs: list[int] = Field(alias='inputs', description='Ordered SSA source values.')
    kind: Literal['unknown', 'constant', 'operation_output', 'local_entry', 'phi', 'call_effect', 'register_composition', 'memory_result'] = Field(alias='kind', description='Semantic value category.')
    persistent: Literal[False, True] = Field(alias='persistent', description='False for ephemeral analysis query values.')
    phi_incoming_edge_ids: list[int] = Field(alias='phiIncomingEdgeIds', description='Incoming CFG edge IDs paired with PHI inputs.')
    register_composition: None | ProgramAnalysisDfgFunctionPageResultRowsItemVariant4RegisterCompositionVariant2 = Field(alias='registerComposition', description='Processor rule for a narrow write composed into a wider register.')
    storage: None | ProgramAnalysisDfgFunctionPageResultRowsItemVariant4StorageVariant2 = Field(alias='storage', description='Physical storage slice, when the value represents machine state.')
    uses: list[ProgramAnalysisDfgFunctionPageResultRowsItemVariant4UsesItem] = Field(alias='uses', description='Ordered consumers and operand slots.')

class ProgramAnalysisDfgFunctionPageResultRowsItemVariant4RegisterCompositionVariant2(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_page_result_rows_item_variant_4_register_composition_variant_2` wire shape."""
    mode: Literal['preserve_unwritten_bits', 'zero_extend_high_bits'] = Field(alias='mode', description='Architectural handling of untouched high bits.')
    written_storage: ProgramAnalysisDfgFunctionPageResultRowsItemVariant4StorageVariant2 = Field(alias='writtenStorage', description='Exact byte slice written by the defining operation.')

class ProgramAnalysisDfgFunctionPageResultRowsItemVariant4StorageVariant2(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_page_result_rows_item_variant_4_storage_variant_2` wire shape."""
    offset: int = Field(alias='offset', description='Byte offset within the address space.')
    size_bytes: int = Field(alias='sizeBytes', description='Width of the represented storage in bytes.')
    space: str = Field(alias='space', description='Processor or memory address-space name.')

class ProgramAnalysisDfgFunctionPageResultRowsItemVariant4UsesItem(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_page_result_rows_item_variant_4_uses_item` wire shape."""
    consumer: int = Field(alias='consumer', description='Consuming operation or analysis-created value ID.')
    consumer_is_value: Literal[False, True] = Field(alias='consumerIsValue', description='True when the consumer field names an analysis-created value.')
    input_ordinal: int = Field(alias='inputOrdinal', description='Zero-based operand slot, retaining duplicate input occurrences.')

class ProgramAnalysisDfgFunctionPageResultRowsItemVariant5(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_page_result_rows_item_variant_5` wire shape."""
    address_value: None | int = Field(alias='addressValue', description='SSA address expression ID.')
    atomic: Literal[False, True] = Field(alias='atomic', description='True for atomic access without a modeled memory order.')
    content_value: None | int = Field(alias='contentValue', description='SSA value loaded or stored.')
    id: int = Field(alias='id', description='Stable access identity.')
    is_write: Literal[False, True] = Field(alias='isWrite', description='True for a write.')
    may_reach_access_ids: list[int] = Field(alias='mayReachAccessIds', description='Immediate prior accesses that may supply this access.')
    memory_space: None | str = Field(alias='memorySpace', description='Memory address space, when known.')
    normalized_base: None | ProgramAnalysisDfgFunctionPageResultRowsItemVariant4StorageVariant2 = Field(alias='normalizedBase', description='Recognized symbolic base storage, when present.')
    normalized_offset: None | int = Field(alias='normalizedOffset', description='Signed byte displacement from the normalized base.')
    operation_id: int = Field(alias='operationId', description='Owning Low P-code operation ID.')
    size_bytes: int = Field(alias='sizeBytes', description='Physical access width in bytes.')
    unknown_effect: Literal[False, True] = Field(alias='unknownEffect', description='True when an unknown effect may alter this access.')
    volatile: Literal[False, True] = Field(alias='volatile', description='True for volatile access semantics.')

class ProgramAnalysisDfgFunctionPageResultRowsItemVariant6(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_page_result_rows_item_variant_6` wire shape."""
    after_operation: int = Field(alias='afterOperation', description='Program point after executing the call.')
    before_operation: int = Field(alias='beforeOperation', description='Program point before executing the call.')
    block_id: int = Field(alias='blockId', description='Owning basic block ID.')
    call_site_id: str = Field(alias='callSiteId', description='Stable call-site identity.')
    direct_target: None | int = Field(alias='directTarget', description='Constant direct address value, when statically present.')
    kind: Literal['unknown', 'direct', 'indirect', 'tail'] = Field(alias='kind', description='Call-transfer class.')
    operation_id: int = Field(alias='operationId', description='Low P-code call operation ID.')
    residual_unknown_target: Literal[False, True] = Field(alias='residualUnknownTarget', description='True while an unknown target/effect alternative remains possible.')
    target_set_version: int = Field(alias='targetSetVersion', description='Call-target overlay revision captured by the graph.')
    target_value: None | int = Field(alias='targetValue', description='Target expression value ID.')

class ProgramAnalysisDfgFunctionSummaryParams(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_summary_params` wire shape."""
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    generation_id: str = Field(alias='generationId', description='Wire value `generationId`.')

class ProgramAnalysisDfgFunctionSummaryResult(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_summary_result` wire shape."""
    cfg_incomplete: Literal[False, True] = Field(alias='cfgIncomplete', description='True when some CFG successors are unresolved.')
    counts: ProgramAnalysisDfgFunctionSummaryResultCounts = Field(alias='counts', description='Counts for each graph section, without materializing its rows.')
    function_key: str = Field(alias='functionKey', description='Stable graph identity in the generation.')
    generation_id: str = Field(alias='generationId', description='Immutable DFG generation pin.')
    graph_revision: int = Field(alias='graphRevision', description='Graph body revision.')
    has_unmodeled_control_flow: Literal[False, True] = Field(alias='hasUnmodeledControlFlow', description='True when the source has a control transfer the graph model does not represent.')
    schema_version: int = Field(alias='schemaVersion', description='Stable local graph wire schema revision.')

class ProgramAnalysisDfgFunctionSummaryResultCounts(WireModel):
    """Typed DTO for the `program_analysis_dfg_function_summary_result_counts` wire shape."""
    blocks: int = Field(alias='blocks', description='Basic blocks.')
    call_boundaries: int = Field(alias='callBoundaries', description='Call-site boundaries.')
    cfg_edges: int = Field(alias='cfgEdges', description='Individual CFG edge occurrences.')
    memory_accesses: int = Field(alias='memoryAccesses', description='LOAD/STORE access facts.')
    operations: int = Field(alias='operations', description='Machine-derived and synthetic Low P-code operations.')
    values: int = Field(alias='values', description='Constants, entries, SSA outputs, joins, and effect values.')

class ProgramAnalysisDfgFunctionsParams(WireModel):
    """Typed DTO for the `program_analysis_dfg_functions_params` wire shape."""
    after_function_key: str | None = Field(default=None, alias='afterFunctionKey', description='Wire value `afterFunctionKey`.')
    generation_id: str = Field(alias='generationId', description='Wire value `generationId`.')
    page_size: int | None = Field(default=None, alias='pageSize', description='Wire value `pageSize`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramAnalysisDfgFunctionsParamsReaderPinVariant2(WireModel):
    """Typed DTO for the `program_analysis_dfg_functions_params_reader_pin_variant_2` wire shape."""
    bundle_id: str = Field(alias='bundleId', description='Immutable bundle identity pinned by this capability.')
    owner_id: str = Field(alias='ownerId', description='Per-reader ownership token required to renew or release the pin.')
    pin_id: str | int = Field(alias='pinId', description='Durable catalog pin identity; large values use canonical decimal text.')

class ProgramAnalysisDfgFunctionsResult(WireModel):
    """Typed DTO for the `program_analysis_dfg_functions_result` wire shape."""
    functions: list[ProgramAnalysisDfgFunctionsResultFunctionsItem] = Field(alias='functions', description='Bounded coverage rows in stable function-key order.')
    generation_id: str = Field(alias='generationId', description='Generation identity that pins the membership rows.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='True when another membership page exists.')
    next_function_key: None | str = Field(alias='nextFunctionKey', description='Exclusive keyset continuation, null when the inventory is exhausted.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramAnalysisDfgFunctionsResultFunctionsItem(WireModel):
    """Typed DTO for the `program_analysis_dfg_functions_result_functions_item` wire shape."""
    availability: Literal['built', 'external', 'unavailable'] = Field(alias='availability', description='Whether the local body has a graph, is external, or is unavailable.')
    frontier_reason: str = Field(alias='frontierReason', description='Explicit reason when no local graph body was produced.')
    function_key: str = Field(alias='functionKey', description='Stable project function identity plus its address-space entry point.')
    graph_revision: int = Field(alias='graphRevision', description='Immutable graph-body revision, zero for functions without a local graph.')
    source_body_revision: int = Field(alias='sourceBodyRevision', description='Revision of the durable Low P-code body used to build the graph.')

class ProgramAnalysisDfgValueFlowPageParams(WireModel):
    """Typed DTO for the `program_analysis_dfg_value_flow_page_params` wire shape."""
    cursor: ProgramAnalysisDfgValueFlowPageParamsCursor | None = Field(default=None, alias='cursor', description='Wire value `cursor`.')
    direction: Literal['forward', 'backward'] | None = Field(default=None, alias='direction', description='Wire value `direction`.')
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    generation_id: str = Field(alias='generationId', description='Wire value `generationId`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    ranges: list[ProgramAnalysisDfgValueFlowPageParamsRangesItem] | None = Field(default=None, alias='ranges', description='Wire value `ranges`.')
    value_id: int | None = Field(default=None, alias='valueId', description='Wire value `valueId`.')
    work_items: int | None = Field(default=None, alias='workItems', description='Wire value `workItems`.')

class ProgramAnalysisDfgValueFlowPageParamsCursor(WireModel):
    """Typed DTO for the `program_analysis_dfg_value_flow_page_params_cursor` wire shape."""
    forward: Literal[False, True] = Field(alias='forward', description='Direction captured by the traversal.')
    function_key: str = Field(alias='functionKey', description='Root function identity wrapping the service cursor.')
    generation_id: str = Field(alias='generationId', description='Generation pin wrapping the service cursor.')
    next_frontier_index: str = Field(alias='nextFrontierIndex', description='Decimal continuation offset for structured frontiers.')
    next_node_index: str = Field(alias='nextNodeIndex', description='Decimal continuation offset for canonical node records.')
    next_transition_index: str = Field(alias='nextTransitionIndex', description='Decimal continuation offset for semantic transitions.')
    page_sequence: str = Field(alias='pageSequence', description='Decimal one-time page sequence.')
    service_instance: str = Field(alias='serviceInstance', description='Decimal service identity to preserve the full unsigned 64-bit token.')
    session_identity: str = Field(alias='sessionIdentity', description='Decimal retained traversal identity.')
    target_snapshot_version: str = Field(alias='targetSnapshotVersion', description='Target-link snapshot revision captured by the traversal.')

class ProgramAnalysisDfgValueFlowPageParamsRangesItem(WireModel):
    """Typed DTO for the `program_analysis_dfg_value_flow_page_params_ranges_item` wire shape."""
    begin_bit: int = Field(alias='beginBit', description='Inclusive first selected bit.')
    end_bit: int = Field(alias='endBit', description='Exclusive bit immediately after the selected range.')

class ProgramAnalysisDfgValueFlowPageResult(WireModel):
    """Typed DTO for the `program_analysis_dfg_value_flow_page_result` wire shape."""
    continuation_unavailable_reason: str = Field(alias='continuationUnavailableReason', description='Reason a cursor is unavailable despite pending work.')
    direction: Literal['forward', 'backward'] = Field(alias='direction', description='Direction requested for this page sequence.')
    frontiers: list[ProgramAnalysisDfgValueFlowPageResultFrontiersItem] = Field(alias='frontiers', description='Newly discovered bounded stopping points.')
    frontiers_truncated: Literal[False, True] = Field(alias='frontiersTruncated', description='True when more unique frontiers existed than the service returned.')
    function_key: str = Field(alias='functionKey', description='Root function identity.')
    generation_id: str = Field(alias='generationId', description='Generation and function that anchor the initial traversal.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='True while exact pending states remain.')
    incomplete: Literal[False, True] = Field(alias='incomplete', description='True when a semantic/resource boundary limited the traversal.')
    incomplete_reason: str = Field(alias='incompleteReason', description='Stable reason for incompleteness, empty for a complete traversal.')
    next_cursor: None | ProgramAnalysisDfgValueFlowPageParamsCursor = Field(alias='nextCursor', description='Opaque next page cursor, or null when traversal work is exhausted.')
    nodes: list[ProgramAnalysisDfgValueFlowPageResultNodesItem] = Field(alias='nodes', description='Newly discovered graph values.')
    target_snapshot_version: int = Field(alias='targetSnapshotVersion', description='Coherent call-target snapshot used by this page sequence.')
    total_frontier_count: int = Field(alias='totalFrontierCount', description='Cumulative number of frontiers discovered.')
    total_node_count: int = Field(alias='totalNodeCount', description='Cumulative number of nodes discovered.')
    total_transition_count: int = Field(alias='totalTransitionCount', description='Cumulative number of transitions discovered.')
    transitions: list[ProgramAnalysisDfgValueFlowPageResultTransitionsItem] = Field(alias='transitions', description='Newly discovered source-to-destination range transitions.')
    visited_states: int = Field(alias='visitedStates', description='Cumulative normalized traversal states examined.')
    work_items_processed: int = Field(alias='workItemsProcessed', description='Unique states expanded in the current RPC request.')

class ProgramAnalysisDfgValueFlowPageResultFrontiersItem(WireModel):
    """Typed DTO for the `program_analysis_dfg_value_flow_page_result_frontiers_item` wire shape."""
    call_chain: list[str] = Field(alias='callChain', description='Matched outer-to-inner call route.')
    call_chain_truncated: Literal[False, True] = Field(alias='callChainTruncated', description='True when the callChain field was intentionally truncated.')
    call_context_id: int = Field(alias='callContextId', description='Result-local interned route identity, or zero when absent.')
    certainty: Literal['unknown', 'proven_no', 'may', 'must'] = Field(alias='certainty', description='Certainty that this stopping route is reachable.')
    guard: str = Field(alias='guard', description='Guard accumulated along this route.')
    node: None | ProgramAnalysisDfgValueFlowPageResultNodesItem = Field(alias='node', description='Nearest known graph node, or null when no node identity can be retained.')
    ranges: list[ProgramAnalysisDfgValueFlowPageParamsRangesItem] = Field(alias='ranges', description='Selected bit ranges affected by the frontier.')
    reason: str = Field(alias='reason', description='Stable reason code.')

class ProgramAnalysisDfgValueFlowPageResultNodesItem(WireModel):
    """Typed DTO for the `program_analysis_dfg_value_flow_page_result_nodes_item` wire shape."""
    function_key: None | str = Field(alias='functionKey', description='Local graph identity, or null for an absolute shared-memory node.')
    global_memory: None | ProgramAnalysisDfgValueFlowPageResultNodesItemGlobalMemoryVariant2 = Field(alias='globalMemory', description='Absolute shared-memory range for global-memory nodes.')
    graph_revision: int = Field(alias='graphRevision', description='Local graph revision, zero for an absolute shared-memory node.')
    id: int = Field(alias='id', description='Local operation/value identity, zero for an absolute shared-memory node.')
    is_operation: Literal[False, True] = Field(alias='isOperation', description='True when id names a Low P-code operation.')

class ProgramAnalysisDfgValueFlowPageResultNodesItemGlobalMemoryVariant2(WireModel):
    """Typed DTO for the `program_analysis_dfg_value_flow_page_result_nodes_item_global_memory_variant_2` wire shape."""
    size_bytes: int = Field(alias='sizeBytes', description='Wire value `sizeBytes`.')
    space: str = Field(alias='space', description='Wire value `space`.')
    start_address: int = Field(alias='startAddress', description='Wire value `startAddress`.')

class ProgramAnalysisDfgValueFlowPageResultTransitionsItem(WireModel):
    """Typed DTO for the `program_analysis_dfg_value_flow_page_result_transitions_item` wire shape."""
    call_chain: list[str] = Field(alias='callChain', description='Static call sites crossed by this transition.')
    certainty: Literal['unknown', 'proven_no', 'may', 'must'] = Field(alias='certainty', description='Route certainty.')
    constant_bit_value: None | bool = Field(alias='constantBitValue', description='Repeated fill bit for a constant-fill mapping.')
    destination: ProgramAnalysisDfgValueFlowPageResultNodesItem = Field(alias='destination', description='Destination SSA node or terminal memory operation.')
    destination_ranges: list[ProgramAnalysisDfgValueFlowPageParamsRangesItem] = Field(alias='destinationRanges', description='Destination bit intervals in LSB coordinates.')
    detail: str = Field(alias='detail', description='Human-readable transformation or frontier detail.')
    guard: str = Field(alias='guard', description='Guard under which this transition is possible.')
    input_ordinal: None | int = Field(alias='inputOrdinal', description='Consumed input slot, when present.')
    operation: str = Field(alias='operation', description='Original Low P-code opcode responsible for the transformation.')
    precision: Literal['exact_mapping', 'conservative_support', 'unresolved'] = Field(alias='precision', description='Precision of the source-to-destination mapping.')
    role: Literal['unknown', 'payload', 'address', 'selector', 'control'] = Field(alias='role', description='Payload, address, selector, control, or unknown dependency role.')
    semantics: Literal['exact_identity', 'extraction_or_composition', 'inversion', 'sign_replication', 'constant_fill', 'computed_dependency', 'unresolved_dependency'] = Field(alias='semantics', description='Transformation semantics; computed influence is never an exact-copy claim.')
    source: None | ProgramAnalysisDfgValueFlowPageResultNodesItem = Field(alias='source', description='Source SSA node, null only for literal/external-memory sources.')
    source_ranges: list[ProgramAnalysisDfgValueFlowPageParamsRangesItem] = Field(alias='sourceRanges', description='Source bit intervals in LSB coordinates.')
    witnesses: list[ProgramAnalysisDfgValueFlowPageResultNodesItem] = Field(alias='witnesses', description='Canonical graph nodes that explain hidden transparent operations.')

class ProgramAnalysisDfgValueFlowReleaseCursorParams(WireModel):
    """Typed DTO for the `program_analysis_dfg_value_flow_release_cursor_params` wire shape."""
    cursor: ProgramAnalysisDfgValueFlowPageParamsCursor = Field(alias='cursor', description='Wire value `cursor`.')

class ProgramAnalysisDfgValueFlowReleaseCursorResult(WireModel):
    """Typed DTO for the `program_analysis_dfg_value_flow_release_cursor_result` wire shape."""
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    generation_id: str = Field(alias='generationId', description='Wire value `generationId`.')
    released_or_already_expired: bool = Field(alias='releasedOrAlreadyExpired', description='Wire value `releasedOrAlreadyExpired`.')

class ProgramAnalysisStatusResult(WireModel):
    """Typed DTO for the `program_analysis_status_result` wire shape."""
    attempt: ProgramAnalysisStatusResultAttempt = Field(alias='attempt', description='Durable attempt state independent of last-good publication.')
    current_project_revision: int = Field(alias='currentProjectRevision', description='Current project revision used to evaluate product freshness.')
    published: ProgramAnalysisStatusResultPublished = Field(alias='published', description='Currently published products and their shared atomic bundle.')

class ProgramAnalysisStatusResultAttempt(WireModel):
    """Typed DTO for the `program_analysis_status_result_attempt` wire shape."""
    active_run_id: str | None = Field(default=None, alias='activeRunId', description='Active worker run identity, omitted before a run exists.')
    current_run_id: str | None = Field(default=None, alias='currentRunId', description='Most recently admitted run identity, omitted before a run exists.')
    last_error: str = Field(alias='lastError', description='Sanitized error from the latest unsuccessful attempt.')
    paused: Literal[False, True] = Field(alias='paused', description='Whether the worker is paused or has a pause request in flight.')
    phase: None | str = Field(alias='phase', description='Current task checkpoint stage, null when no task exists.')
    progress_completed: int = Field(alias='progressCompleted', description='Completed durable work units for the current task.')
    progress_total: int = Field(alias='progressTotal', description='Total known work units for the current task.')
    state: str = Field(alias='state', description='Durable task state such as completed, running, failed, or not_requested.')
    task_id: None | int = Field(alias='taskId', description='Stable task identity, null before a build is requested.')

class ProgramAnalysisStatusResultPublished(WireModel):
    """Typed DTO for the `program_analysis_status_result_published` wire shape."""
    bundle: None | ProgramAnalysisStatusResultPublishedBundleVariant2 = Field(alias='bundle', description='Shared publication manifest, or null before the first successful product.')
    freshness: Literal['not_built', 'current', 'stale'] = Field(alias='freshness', description='Freshness of the current DFG product against project revision.')
    global_dfg: None | ProgramAnalysisStatusResultPublishedGlobalDfgVariant2 = Field(alias='globalDfg', description='Active Global DFG generation, or null before a successful build.')
    program_semantic_model: None | ProgramAnalysisStatusResultPublishedProgramSemanticModelVariant2 = Field(alias='programSemanticModel', description='Active PSM generation, or null when only DFG has been built.')
    psm_freshness: Literal['not_built', 'current', 'stale'] = Field(alias='psmFreshness', description='Freshness of the PSM product against project revision.')

class ProgramAnalysisStatusResultPublishedBundleVariant2(WireModel):
    """Typed DTO for the `program_analysis_status_result_published_bundle_variant_2` wire shape."""
    bundle_id: str = Field(alias='bundleId', description='Immutable bundle identity.')
    global_dfg_generation_id: str = Field(alias='globalDfgGenerationId', description='DFG generation selected by the bundle.')
    program_semantic_model_generation_id: None | str = Field(alias='programSemanticModelGenerationId', description='PSM generation selected by the bundle, or null for DFG-only publication.')
    publication_revision: int = Field(alias='publicationRevision', description='Project revision when the bundle became visible.')
    source_revision: int = Field(alias='sourceRevision', description='Project source revision covered by the bundle.')

class ProgramAnalysisStatusResultPublishedGlobalDfgVariant2(WireModel):
    """Typed DTO for the `program_analysis_status_result_published_global_dfg_variant_2` wire shape."""
    coverage: ProgramAnalysisStatusResultPublishedGlobalDfgVariant2Coverage = Field(alias='coverage', description='Function coverage split by built, external, and unavailable outcomes.')
    generation_id: str = Field(alias='generationId', description='Immutable generation identity used to pin every graph query.')
    partial: Literal[False, True] = Field(alias='partial', description='True when at least one function is external or unavailable.')
    publication_revision: int = Field(alias='publicationRevision', description='Project revision at which the generation pointer was published.')
    source_revision: int = Field(alias='sourceRevision', description='Project revision whose machine inputs were consumed by this generation.')

class ProgramAnalysisStatusResultPublishedGlobalDfgVariant2Coverage(WireModel):
    """Typed DTO for the `program_analysis_status_result_published_global_dfg_variant_2_coverage` wire shape."""
    external_functions: int = Field(alias='externalFunctions', description='Imported or external function declarations without local bodies.')
    functions_seen: int = Field(alias='functionsSeen', description='Project functions inventoried for this generation.')
    graphs_built: int = Field(alias='graphsBuilt', description='Local graph bodies successfully built and published.')
    unavailable_functions: int = Field(alias='unavailableFunctions', description='Local functions whose graph body could not be built.')

class ProgramAnalysisStatusResultPublishedProgramSemanticModelVariant2(WireModel):
    """Typed DTO for the `program_analysis_status_result_published_program_semantic_model_variant_2` wire shape."""
    complete: Literal[False, True] = Field(alias='complete', description='True only when the recorded build policy reported no unresolved frontier.')
    dfg_generation_id: str = Field(alias='dfgGenerationId', description='DFG generation whose machine facts this model analyzed.')
    encoded_bytes: int = Field(alias='encodedBytes', description='Exact encoded byte count of the immutable PSM snapshot.')
    freshness: Literal['not_built', 'current', 'stale'] = Field(alias='freshness', description='Product-level freshness copied from the atomic analysis bundle.')
    function_count: int = Field(alias='functionCount', description='Number of inventoried source functions represented by the model.')
    generation_id: str = Field(alias='generationId', description='Immutable PSM generation identity.')
    model_id: str = Field(alias='modelId', description='Stable semantic model identity from the Class Recovery service.')
    occurrence_count: int = Field(alias='occurrenceCount', description='Number of canonical operation/value occurrences retained by the model.')
    publication_revision: int = Field(alias='publicationRevision', description='Project revision at which the PSM pointer was published.')
    snapshot_locator: str = Field(alias='snapshotLocator', description='Durable compact snapshot locator; implementation details stay backend-owned.')
    source_revision: int = Field(alias='sourceRevision', description='Project revision whose machine inputs were analyzed.')

class ProgramSemanticsContextParams(WireModel):
    """Typed DTO for the `program_semantics_context_params` wire shape."""
    context_id: int = Field(alias='contextId', description='Wire value `contextId`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')

class ProgramSemanticsContextResult(WireModel):
    """Typed DTO for the `program_semantics_context_result` wire shape."""
    context: None | ProgramSemanticsContextResultContextVariant2 = Field(alias='context', description='Wire value `context`.')
    context_id: int = Field(alias='contextId', description='Wire value `contextId`.')
    found: Literal[False, True] = Field(alias='found', description='Wire value `found`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')

class ProgramSemanticsContextResultContextVariant2(WireModel):
    """Typed DTO for the `program_semantics_context_result_context_variant_2` wire shape."""
    alternative_contexts: list[int] = Field(alias='alternativeContexts', description='Wire value `alternativeContexts`.')
    conjunctive_contexts: list[int] = Field(alias='conjunctiveContexts', description='Wire value `conjunctiveContexts`.')
    context_id: int = Field(alias='contextId', description='Wire value `contextId`.')
    evidence: Literal['unknown', 'may', 'must', 'hypothesis'] = Field(alias='evidence', description='Wire value `evidence`.')
    function_key: None | str = Field(alias='functionKey', description='Wire value `functionKey`.')
    guard_alternatives: list[ProgramSemanticsContextResultContextVariant2GuardAlternativesItem] = Field(alias='guardAlternatives', description='Wire value `guardAlternatives`.')
    predicate: str = Field(alias='predicate', description='Wire value `predicate`.')
    subject: None | ProgramSemanticsContextResultContextVariant2SubjectVariant2 = Field(alias='subject', description='Wire value `subject`.')
    typed_predicates: list[ProgramSemanticsContextResultContextVariant2TypedPredicatesItem] = Field(alias='typedPredicates', description='Wire value `typedPredicates`.')

class ProgramSemanticsContextResultContextVariant2GuardAlternativesItem(WireModel):
    """Typed DTO for the `program_semantics_context_result_context_variant_2_guard_alternatives_item` wire shape."""
    complete: Literal[False, True] = Field(alias='complete', description='Wire value `complete`.')
    predicates: list[ProgramSemanticsContextResultContextVariant2TypedPredicatesItem] = Field(alias='predicates', description='Wire value `predicates`.')

class ProgramSemanticsContextResultContextVariant2SubjectVariant2(WireModel):
    """Typed DTO for the `program_semantics_context_result_context_variant_2_subject_variant_2` wire shape."""
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    node_kind: Literal['unknown', 'operation', 'value', 'global_memory', 'implicit_entry_port'] = Field(alias='nodeKind', description='Wire value `nodeKind`.')
    stable_anchor: str = Field(alias='stableAnchor', description='Wire value `stableAnchor`.')

class ProgramSemanticsContextResultContextVariant2TypedPredicatesItem(WireModel):
    """Typed DTO for the `program_semantics_context_result_context_variant_2_typed_predicates_item` wire shape."""
    alternative_group: int = Field(alias='alternativeGroup', description='Wire value `alternativeGroup`.')
    branch_condition: ProgramSemanticsContextResultContextVariant2SubjectVariant2 = Field(alias='branchCondition', description='Wire value `branchCondition`.')
    comparison_operation: None | ProgramSemanticsContextResultContextVariant2SubjectVariant2 = Field(alias='comparisonOperation', description='Wire value `comparisonOperation`.')
    controlling_edge: int = Field(alias='controllingEdge', description='Wire value `controllingEdge`.')
    evidence: Literal['unknown', 'may', 'must', 'hypothesis'] = Field(alias='evidence', description='Wire value `evidence`.')
    left: ProgramSemanticsContextResultContextVariant2SubjectVariant2 = Field(alias='left', description='Wire value `left`.')
    left_mask: None | str = Field(alias='leftMask', description='Wire value `leftMask`.')
    left_width_bits: int = Field(alias='leftWidthBits', description='Wire value `leftWidthBits`.')
    operator: Literal['unknown', 'equal', 'not_equal', 'signed_less', 'signed_less_equal', 'signed_greater', 'signed_greater_equal', 'unsigned_less', 'unsigned_less_equal', 'unsigned_greater', 'unsigned_greater_equal', 'nonzero', 'zero'] = Field(alias='operator', description='Wire value `operator`.')
    right: None | ProgramSemanticsContextResultContextVariant2SubjectVariant2 = Field(alias='right', description='Wire value `right`.')
    right_mask: None | str = Field(alias='rightMask', description='Wire value `rightMask`.')
    right_width_bits: int = Field(alias='rightWidthBits', description='Wire value `rightWidthBits`.')

class ProgramSemanticsDispatchParams(WireModel):
    """Typed DTO for the `program_semantics_dispatch_params` wire shape."""
    after_callsite_anchor: None | str | None = Field(default=None, alias='afterCallsiteAnchor', description='Wire value `afterCallsiteAnchor`.')
    callsite_anchor: None | str | None = Field(default=None, alias='callsiteAnchor', description='Wire value `callsiteAnchor`.')
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramSemanticsDispatchResult(WireModel):
    """Typed DTO for the `program_semantics_dispatch_result` wire shape."""
    dispatches: list[ProgramSemanticsDispatchResultDispatchesItem] = Field(alias='dispatches', description='Wire value `dispatches`.')
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    next_callsite_anchor: None | str = Field(alias='nextCallsiteAnchor', description='Wire value `nextCallsiteAnchor`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramSemanticsDispatchResultDispatchesItem(WireModel):
    """Typed DTO for the `program_semantics_dispatch_result_dispatches_item` wire shape."""
    callsite_anchor: str = Field(alias='callsiteAnchor', description='Wire value `callsiteAnchor`.')
    fact: ProgramSemanticsDispatchResultDispatchesItemFact = Field(alias='fact', description='Wire value `fact`.')
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')

class ProgramSemanticsDispatchResultDispatchesItemFact(WireModel):
    """Typed DTO for the `program_semantics_dispatch_result_dispatches_item_fact` wire shape."""
    callsite: ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='callsite', description='Wire value `callsite`.')
    candidate_entries: list[ProgramSemanticsDispatchResultDispatchesItemFactCandidateFunctionsItemEntry] = Field(alias='candidateEntries', description='Wire value `candidateEntries`.')
    candidate_functions: list[ProgramSemanticsDispatchResultDispatchesItemFactCandidateFunctionsItem] = Field(alias='candidateFunctions', description='Wire value `candidateFunctions`.')
    expression_resolution_complete: Literal[False, True] = Field(alias='expressionResolutionComplete', description='Wire value `expressionResolutionComplete`.')
    image_reads: list[ProgramSemanticsDispatchResultDispatchesItemFactImageReadsItem] = Field(alias='imageReads', description='Wire value `imageReads`.')
    residual_unknown: Literal[False, True] = Field(alias='residualUnknown', description='Wire value `residualUnknown`.')
    value_flow: list[ProgramSemanticsDispatchResultDispatchesItemFactValueFlowItem] = Field(alias='valueFlow', description='Wire value `valueFlow`.')

class ProgramSemanticsDispatchResultDispatchesItemFactCandidateFunctionsItem(WireModel):
    """Typed DTO for the `program_semantics_dispatch_result_dispatches_item_fact_candidate_functions_item` wire shape."""
    entry: ProgramSemanticsDispatchResultDispatchesItemFactCandidateFunctionsItemEntry = Field(alias='entry', description='Wire value `entry`.')
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')

class ProgramSemanticsDispatchResultDispatchesItemFactCandidateFunctionsItemEntry(WireModel):
    """Typed DTO for the `program_semantics_dispatch_result_dispatches_item_fact_candidate_functions_item_entry` wire shape."""
    offset: str | int = Field(alias='offset', description="Values beyond JavaScript's exact-integer range are decimal strings.")
    space: str = Field(alias='space', description='Wire value `space`.')

class ProgramSemanticsDispatchResultDispatchesItemFactImageReadsItem(WireModel):
    """Typed DTO for the `program_semantics_dispatch_result_dispatches_item_fact_image_reads_item` wire shape."""
    address: ProgramSemanticsDispatchResultDispatchesItemFactCandidateFunctionsItemEntry = Field(alias='address', description='Wire value `address`.')
    executable: Literal[False, True] = Field(alias='executable', description='Wire value `executable`.')
    image_content_id: None | str = Field(alias='imageContentId', description='Wire value `imageContentId`.')
    load: ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='load', description='Wire value `load`.')
    mapped_bytes: int = Field(alias='mappedBytes', description='Wire value `mappedBytes`.')
    read_only: Literal[False, True] = Field(alias='readOnly', description='Wire value `readOnly`.')
    relocation_kind: str = Field(alias='relocationKind', description='Wire value `relocationKind`.')
    resolution: str = Field(alias='resolution', description='Wire value `resolution`.')
    width_bytes: int = Field(alias='widthBytes', description='Wire value `widthBytes`.')

class ProgramSemanticsDispatchResultDispatchesItemFactValueFlowItem(WireModel):
    """Typed DTO for the `program_semantics_dispatch_result_dispatches_item_fact_value_flow_item` wire shape."""
    certainty: Literal['unknown', 'may', 'must', 'hypothesis'] = Field(alias='certainty', description='Wire value `certainty`.')
    destination: ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='destination', description='Wire value `destination`.')
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    source: ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='source', description='Wire value `source`.')

class ProgramSemanticsExplainParams(WireModel):
    """Typed DTO for the `program_semantics_explain_params` wire shape."""
    after_proof_index: None | int | None = Field(default=None, alias='afterProofIndex', description='Wire value `afterProofIndex`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    relation_index: int = Field(alias='relationIndex', description='Wire value `relationIndex`.')

class ProgramSemanticsExplainResult(WireModel):
    """Typed DTO for the `program_semantics_explain_result` wire shape."""
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    next_cursor: None | int = Field(alias='nextCursor', description='Wire value `nextCursor`.')
    proof_items: list[dict[str, JsonValue]] = Field(alias='proofItems', description='Wire value `proofItems`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    relation: None | ProgramSemanticsExplainResultRelationVariant2 = Field(alias='relation', description='Wire value `relation`.')
    relation_index: int = Field(alias='relationIndex', description='Wire value `relationIndex`.')

class ProgramSemanticsExplainResultProofItemsItemParentVariant1(WireModel):
    """Typed DTO for the `program_semantics_explain_result_proof_items_item_parent_variant_1` wire shape."""
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    relation_index: int = Field(alias='relationIndex', description='Wire value `relationIndex`.')

class ProgramSemanticsExplainResultProofItemsItemParentVariant2(WireModel):
    """Typed DTO for the `program_semantics_explain_result_proof_items_item_parent_variant_2` wire shape."""
    bundle_index: int = Field(alias='bundleIndex', description='Wire value `bundleIndex`.')
    kind: str = Field(alias='kind', description='Wire value `kind`.')

class ProgramSemanticsExplainResultRelationVariant2(WireModel):
    """Typed DTO for the `program_semantics_explain_result_relation_variant_2` wire shape."""
    claim: ProgramSemanticsRelationsResultRelationsItem = Field(alias='claim', description='Wire value `claim`.')
    destination_function_key: str = Field(alias='destinationFunctionKey', description='Wire value `destinationFunctionKey`.')
    destination_local_id: str | int = Field(alias='destinationLocalId', description='Wire value `destinationLocalId`.')
    destination_node_kind: Literal['operation', 'value', 'global_memory', 'implicit_entry_port'] = Field(alias='destinationNodeKind', description='Wire value `destinationNodeKind`.')
    relation_index: int = Field(alias='relationIndex', description='Wire value `relationIndex`.')
    relation_kind: int = Field(alias='relationKind', description='Wire value `relationKind`.')
    source_function_key: str = Field(alias='sourceFunctionKey', description='Wire value `sourceFunctionKey`.')
    source_local_id: str | int = Field(alias='sourceLocalId', description='Wire value `sourceLocalId`.')
    source_node_kind: Literal['operation', 'value', 'global_memory', 'implicit_entry_port'] = Field(alias='sourceNodeKind', description='Wire value `sourceNodeKind`.')

class ProgramSemanticsFieldEvidenceParams(WireModel):
    """Typed DTO for the `program_semantics_field_evidence_params` wire shape."""
    anchor_kind: Literal['operation', 'content'] = Field(alias='anchorKind', description='Wire value `anchorKind`.')
    cursor: None | ProgramSemanticsFieldEvidenceParamsCursorVariant2 | None = Field(default=None, alias='cursor', description='Wire value `cursor`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    stable_anchor: str = Field(alias='stableAnchor', description='Wire value `stableAnchor`.')

class ProgramSemanticsFieldEvidenceParamsCursorVariant2(WireModel):
    """Typed DTO for the `program_semantics_field_evidence_params_cursor_variant_2` wire shape."""
    field_index: int = Field(alias='fieldIndex', description='Wire value `fieldIndex`.')
    group_id: int = Field(alias='groupId', description='Wire value `groupId`.')

class ProgramSemanticsFieldEvidenceResult(WireModel):
    """Typed DTO for the `program_semantics_field_evidence_result` wire shape."""
    anchor_kind: Literal['operation', 'content'] = Field(alias='anchorKind', description='Wire value `anchorKind`.')
    fields: list[ProgramSemanticsFieldEvidenceResultFieldsItem] = Field(alias='fields', description='Wire value `fields`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    next_cursor: None | ProgramSemanticsFieldEvidenceParamsCursorVariant2 = Field(alias='nextCursor', description='Wire value `nextCursor`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    stable_anchor: str = Field(alias='stableAnchor', description='Wire value `stableAnchor`.')

class ProgramSemanticsFieldEvidenceResultFieldsItem(WireModel):
    """Typed DTO for the `program_semantics_field_evidence_result_fields_item` wire shape."""
    access_width_bytes: int = Field(alias='accessWidthBytes', description='Wire value `accessWidthBytes`.')
    address_terms: list[ProgramSemanticsGroupFieldsResultFieldsItemAddressTermsItem] = Field(alias='addressTerms', description='Wire value `addressTerms`.')
    array_stride_bytes: None | int = Field(alias='arrayStrideBytes', description='Wire value `arrayStrideBytes`.')
    bit_mappings: list[ProgramSemanticsGroupFieldsResultFieldsItemBitMappingsItem] = Field(alias='bitMappings', description='Wire value `bitMappings`.')
    byte_offset: int = Field(alias='byteOffset', description='Wire value `byteOffset`.')
    content_anchor: str = Field(alias='contentAnchor', description='Wire value `contentAnchor`.')
    content_reference: None | ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='contentReference', description='Optional function-local DFG value or memory endpoint that supplied the field contents.')
    context_id: int = Field(alias='contextId', description='Wire value `contextId`.')
    evidence_strength: Literal['unknown', 'may', 'must', 'hypothesis'] = Field(alias='evidenceStrength', description='Wire value `evidenceStrength`.')
    field_index: int = Field(alias='fieldIndex', description='Wire value `fieldIndex`.')
    group_id: int = Field(alias='groupId', description='Wire value `groupId`.')
    guard: str = Field(alias='guard', description='Wire value `guard`.')
    is_write: Literal[False, True] = Field(alias='isWrite', description='Wire value `isWrite`.')
    logical_bits: None | ProgramSemanticsGroupFieldsResultFieldsItemLogicalBitsVariant2 = Field(alias='logicalBits', description='Wire value `logicalBits`.')
    operation_anchor: str = Field(alias='operationAnchor', description='Wire value `operationAnchor`.')
    operation_reference: ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='operationReference', description='Exact function-local Global DFG operation occurrence used to navigate to field evidence.')

class ProgramSemanticsFrontiersParams(WireModel):
    """Typed DTO for the `program_semantics_frontiers_params` wire shape."""
    after_frontier_index: int | None = Field(default=None, alias='afterFrontierIndex', description='Wire value `afterFrontierIndex`.')
    function_key: str | None = Field(default=None, alias='functionKey', description='Wire value `functionKey`.')
    group_id: int | None = Field(default=None, alias='groupId', description='Wire value `groupId`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    reason: str | None = Field(default=None, alias='reason', description='Wire value `reason`.')

class ProgramSemanticsFrontiersResult(WireModel):
    """Typed DTO for the `program_semantics_frontiers_result` wire shape."""
    frontiers: list[ProgramSemanticsFrontiersResultFrontiersItem] = Field(alias='frontiers', description='Wire value `frontiers`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    next_frontier_index: None | int = Field(alias='nextFrontierIndex', description='Wire value `nextFrontierIndex`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramSemanticsFrontiersResultFrontiersItem(WireModel):
    """Typed DTO for the `program_semantics_frontiers_result_frontiers_item` wire shape."""
    bit_range: None | ProgramSemanticsFrontiersResultFrontiersItemBitRangeVariant2 = Field(alias='bitRange', description='Wire value `bitRange`.')
    context_id: None | int = Field(alias='contextId', description='Wire value `contextId`.')
    explanation: str = Field(alias='explanation', description='Wire value `explanation`.')
    frontier_index: int = Field(alias='frontierIndex', description='Wire value `frontierIndex`.')
    object_group: None | int = Field(alias='objectGroup', description='Wire value `objectGroup`.')
    occurrence: None | ProgramSemanticsContextResultContextVariant2SubjectVariant2 = Field(alias='occurrence', description='Wire value `occurrence`.')
    reason: str = Field(alias='reason', description='Wire value `reason`.')

class ProgramSemanticsFrontiersResultFrontiersItemBitRangeVariant2(WireModel):
    """Typed DTO for the `program_semantics_frontiers_result_frontiers_item_bit_range_variant_2` wire shape."""
    begin_bit: int = Field(alias='beginBit', description='Wire value `beginBit`.')
    end_bit: int = Field(alias='endBit', description='Wire value `endBit`.')

class ProgramSemanticsFunctionGroupsParams(WireModel):
    """Typed DTO for the `program_semantics_function_groups_params` wire shape."""
    after_group_id: int | None = Field(default=None, alias='afterGroupId', description='Wire value `afterGroupId`.')
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramSemanticsFunctionGroupsResult(WireModel):
    """Typed DTO for the `program_semantics_function_groups_result` wire shape."""
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    groups: list[ProgramSemanticsFunctionGroupsResultGroupsItem] = Field(alias='groups', description='Wire value `groups`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    next_group_id: None | int = Field(alias='nextGroupId', description='Wire value `nextGroupId`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Echo this opaque capability on the next keyset page; null after the terminal page.')

class ProgramSemanticsFunctionGroupsResultGroupsItem(WireModel):
    """Typed DTO for the `program_semantics_function_groups_result_groups_item` wire shape."""
    abstract_region: None | int = Field(alias='abstractRegion', description='Wire value `abstractRegion`.')
    field_count: int = Field(alias='fieldCount', description='Wire value `fieldCount`.')
    function_root_count: int = Field(alias='functionRootCount', description='Wire value `functionRootCount`.')
    group_id: int = Field(alias='groupId', description='Wire value `groupId`.')
    incomplete: Literal[False, True] = Field(alias='incomplete', description='Wire value `incomplete`.')
    observed_layout_shape: None | int = Field(alias='observedLayoutShape', description='Wire value `observedLayoutShape`.')
    related_group_count: int = Field(alias='relatedGroupCount', description='Wire value `relatedGroupCount`.')
    root_count: int = Field(alias='rootCount', description='Wire value `rootCount`.')
    stack_activation_ambiguous: Literal[False, True] = Field(alias='stackActivationAmbiguous', description='Wire value `stackActivationAmbiguous`.')

class ProgramSemanticsGroupFieldsParams(WireModel):
    """Typed DTO for the `program_semantics_group_fields_params` wire shape."""
    after_field_index: int | None = Field(default=None, alias='afterFieldIndex', description='Wire value `afterFieldIndex`.')
    group_id: int = Field(alias='groupId', description='Wire value `groupId`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramSemanticsGroupFieldsResult(WireModel):
    """Typed DTO for the `program_semantics_group_fields_result` wire shape."""
    fields: list[ProgramSemanticsGroupFieldsResultFieldsItem] = Field(alias='fields', description='Wire value `fields`.')
    group_id: int = Field(alias='groupId', description='Wire value `groupId`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    next_field_index: None | int = Field(alias='nextFieldIndex', description='Wire value `nextFieldIndex`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramSemanticsGroupFieldsResultFieldsItem(WireModel):
    """Typed DTO for the `program_semantics_group_fields_result_fields_item` wire shape."""
    access_width_bytes: int = Field(alias='accessWidthBytes', description='Wire value `accessWidthBytes`.')
    address_terms: list[ProgramSemanticsGroupFieldsResultFieldsItemAddressTermsItem] = Field(alias='addressTerms', description='Wire value `addressTerms`.')
    array_stride_bytes: None | int = Field(alias='arrayStrideBytes', description='Wire value `arrayStrideBytes`.')
    bit_mappings: list[ProgramSemanticsGroupFieldsResultFieldsItemBitMappingsItem] = Field(alias='bitMappings', description='Wire value `bitMappings`.')
    byte_offset: int = Field(alias='byteOffset', description='Wire value `byteOffset`.')
    content_anchor: str = Field(alias='contentAnchor', description='Wire value `contentAnchor`.')
    content_reference: None | ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='contentReference', description='Optional function-local DFG value or memory endpoint that supplied the field contents.')
    context_id: int = Field(alias='contextId', description='Wire value `contextId`.')
    evidence_strength: Literal['unknown', 'may', 'must', 'hypothesis'] = Field(alias='evidenceStrength', description='Wire value `evidenceStrength`.')
    field_index: int = Field(alias='fieldIndex', description='Wire value `fieldIndex`.')
    guard: str = Field(alias='guard', description='Wire value `guard`.')
    is_write: Literal[False, True] = Field(alias='isWrite', description='Wire value `isWrite`.')
    logical_bits: None | ProgramSemanticsGroupFieldsResultFieldsItemLogicalBitsVariant2 = Field(alias='logicalBits', description='Wire value `logicalBits`.')
    operation_anchor: str = Field(alias='operationAnchor', description='Wire value `operationAnchor`.')
    operation_reference: ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='operationReference', description='Exact function-local Global DFG operation occurrence used to navigate to field evidence.')

class ProgramSemanticsGroupFieldsResultFieldsItemAddressTermsItem(WireModel):
    """Typed DTO for the `program_semantics_group_fields_result_fields_item_address_terms_item` wire shape."""
    index_occurrence: int = Field(alias='indexOccurrence', description='Wire value `indexOccurrence`.')
    stride_bytes: int = Field(alias='strideBytes', description='Wire value `strideBytes`.')

class ProgramSemanticsGroupFieldsResultFieldsItemBitMappingsItem(WireModel):
    """Typed DTO for the `program_semantics_group_fields_result_fields_item_bit_mappings_item` wire shape."""
    memory_begin_bit: int = Field(alias='memoryBeginBit', description='Wire value `memoryBeginBit`.')
    memory_end_bit: int = Field(alias='memoryEndBit', description='Wire value `memoryEndBit`.')
    value_begin_bit: int = Field(alias='valueBeginBit', description='Wire value `valueBeginBit`.')
    value_end_bit: int = Field(alias='valueEndBit', description='Wire value `valueEndBit`.')

class ProgramSemanticsGroupFieldsResultFieldsItemLogicalBitsVariant2(WireModel):
    """Typed DTO for the `program_semantics_group_fields_result_fields_item_logical_bits_variant_2` wire shape."""
    begin_bit: int = Field(alias='beginBit', description='Wire value `beginBit`.')
    end_bit: int = Field(alias='endBit', description='Wire value `endBit`.')

class ProgramSemanticsGroupFieldsResultFieldsItemOperationReference(WireModel):
    """Typed DTO for the `program_semantics_group_fields_result_fields_item_operation_reference` wire shape."""
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    local_id: str | int = Field(alias='localId', description='Wire value `localId`.')
    node_kind: Literal['operation', 'value', 'global_memory', 'implicit_entry_port'] = Field(alias='nodeKind', description='Wire value `nodeKind`.')
    stable_anchor: str | None = Field(default=None, alias='stableAnchor', description='Wire value `stableAnchor`.')

class ProgramSemanticsGroupParams(WireModel):
    """Typed DTO for the `program_semantics_group_params` wire shape."""
    after_function_key: str | None = Field(default=None, alias='afterFunctionKey', description='Wire value `afterFunctionKey`.')
    group_id: int = Field(alias='groupId', description='Wire value `groupId`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramSemanticsGroupRelationsParams(WireModel):
    """Typed DTO for the `program_semantics_group_relations_params` wire shape."""
    after_related_group_id: int | None = Field(default=None, alias='afterRelatedGroupId', description='Wire value `afterRelatedGroupId`.')
    group_id: int = Field(alias='groupId', description='Wire value `groupId`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramSemanticsGroupRelationsResult(WireModel):
    """Typed DTO for the `program_semantics_group_relations_result` wire shape."""
    group_id: int = Field(alias='groupId', description='Wire value `groupId`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    next_related_group_id: None | int = Field(alias='nextRelatedGroupId', description='Wire value `nextRelatedGroupId`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    related_group_ids: list[int] = Field(alias='relatedGroupIds', description='Wire value `relatedGroupIds`.')

class ProgramSemanticsGroupResult(WireModel):
    """Typed DTO for the `program_semantics_group_result` wire shape."""
    contributors: list[ProgramSemanticsGroupResultContributorsItem] = Field(alias='contributors', description='Wire value `contributors`.')
    group: ProgramSemanticsGroupResultGroup = Field(alias='group', description='Wire value `group`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    next_function_key: None | str = Field(alias='nextFunctionKey', description='Wire value `nextFunctionKey`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramSemanticsGroupResultContributorsItem(WireModel):
    """Typed DTO for the `program_semantics_group_result_contributors_item` wire shape."""
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    function_root_count: int = Field(alias='functionRootCount', description='Wire value `functionRootCount`.')

class ProgramSemanticsGroupResultGroup(WireModel):
    """Typed DTO for the `program_semantics_group_result_group` wire shape."""
    abstract_region: None | int = Field(alias='abstractRegion', description='Wire value `abstractRegion`.')
    field_count: int = Field(alias='fieldCount', description='Wire value `fieldCount`.')
    group_id: int = Field(alias='groupId', description='Wire value `groupId`.')
    incomplete: Literal[False, True] = Field(alias='incomplete', description='Wire value `incomplete`.')
    observed_layout_shape: None | int = Field(alias='observedLayoutShape', description='Wire value `observedLayoutShape`.')
    related_group_count: int = Field(alias='relatedGroupCount', description='Wire value `relatedGroupCount`.')
    root_count: int = Field(alias='rootCount', description='Wire value `rootCount`.')
    stack_activation_ambiguous: Literal[False, True] = Field(alias='stackActivationAmbiguous', description='Wire value `stackActivationAmbiguous`.')

class ProgramSemanticsNodeViewsParams(WireModel):
    """Typed DTO for the `program_semantics_node_views_params` wire shape."""
    after_group_id: int | None = Field(default=None, alias='afterGroupId', description='Wire value `afterGroupId`.')
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    local_id: str | int = Field(alias='localId', description='Wire value `localId`.')
    node_kind: Literal['operation', 'value', 'global_memory', 'implicit_entry_port'] = Field(alias='nodeKind', description='Wire value `nodeKind`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramSemanticsNodeViewsResult(WireModel):
    """Typed DTO for the `program_semantics_node_views_result` wire shape."""
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    groups: list[ProgramSemanticsFunctionGroupsResultGroupsItem] = Field(alias='groups', description='Wire value `groups`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    local_id: str | int = Field(alias='localId', description='Wire value `localId`.')
    next_group_id: None | int = Field(alias='nextGroupId', description='Wire value `nextGroupId`.')
    node_kind: Literal['operation', 'value', 'global_memory', 'implicit_entry_port'] = Field(alias='nodeKind', description='Wire value `nodeKind`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')

class ProgramSemanticsProofsParams(WireModel):
    """Typed DTO for the `program_semantics_proofs_params` wire shape."""
    after_proof_index: None | int | None = Field(default=None, alias='afterProofIndex', description='Wire value `afterProofIndex`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    relation_index: int = Field(alias='relationIndex', description='Wire value `relationIndex`.')

class ProgramSemanticsProofsResult(WireModel):
    """Typed DTO for the `program_semantics_proofs_result` wire shape."""
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    next_cursor: None | int = Field(alias='nextCursor', description='Wire value `nextCursor`.')
    proofs: list[ProgramSemanticsProofsResultProofsItem] = Field(alias='proofs', description='Wire value `proofs`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    relation_index: int = Field(alias='relationIndex', description='Wire value `relationIndex`.')

class ProgramSemanticsProofsResultProofsItem(WireModel):
    """Typed DTO for the `program_semantics_proofs_result_proofs_item` wire shape."""
    item: ProgramSemanticsProofsResultProofsItemItemVariant1 | ProgramSemanticsProofsResultProofsItemItemVariant2 | ProgramSemanticsProofsResultProofsItemItemVariant3 = Field(alias='item', description='Wire value `item`.')
    proof_index: int = Field(alias='proofIndex', description='Wire value `proofIndex`.')

class ProgramSemanticsProofsResultProofsItemItemVariant1(WireModel):
    """Typed DTO for the `program_semantics_proofs_result_proofs_item_item_variant_1` wire shape."""
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    occurrence: ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='occurrence', description='Wire value `occurrence`.')

class ProgramSemanticsProofsResultProofsItemItemVariant2(WireModel):
    """Typed DTO for the `program_semantics_proofs_result_proofs_item_item_variant_2` wire shape."""
    bundle_index: int = Field(alias='bundleIndex', description='Wire value `bundleIndex`.')
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    premise_composition: int = Field(alias='premiseComposition', description='Wire value `premiseComposition`.')
    rule_id: int = Field(alias='ruleId', description='Wire value `ruleId`.')
    rule_version: int = Field(alias='ruleVersion', description='Wire value `ruleVersion`.')

class ProgramSemanticsProofsResultProofsItemItemVariant3(WireModel):
    """Typed DTO for the `program_semantics_proofs_result_proofs_item_item_variant_3` wire shape."""
    bundle_index: int = Field(alias='bundleIndex', description='Wire value `bundleIndex`.')
    kind: Literal['bundle_premise', 'bundle_provenance'] = Field(alias='kind', description='Wire value `kind`.')
    occurrence: ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='occurrence', description='Wire value `occurrence`.')
    ordinal: int = Field(alias='ordinal', description='Wire value `ordinal`.')

class ProgramSemanticsRelationsParams(WireModel):
    """Typed DTO for the `program_semantics_relations_params` wire shape."""
    after_cursor: None | ProgramSemanticsRelationsParamsAfterCursorVariant2 | None = Field(default=None, alias='afterCursor', description='Wire value `afterCursor`.')
    direction: Literal['incoming', 'outgoing'] = Field(alias='direction', description='Wire value `direction`.')
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    local_id: str | int = Field(alias='localId', description='Wire value `localId`.')
    node_kind: Literal['operation', 'value', 'global_memory', 'implicit_entry_port'] = Field(alias='nodeKind', description='Wire value `nodeKind`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    relation_kind: Literal['computed_dependency', 'exact_bits', 'same_object', 'may_alias', 'subobject', 'points_to', 'same_type', 'compatible_type', 'semantic_tag', 'call_argument', 'call_return', 'phi_alternative', 'memory_value', 'address_expression', 'semantic_quantity', 'external_callback_capture', 'external_callback_event', 'type_assignability'] | None = Field(default=None, alias='relationKind', description='Wire value `relationKind`.')

class ProgramSemanticsRelationsParamsAfterCursorVariant2(WireModel):
    """Typed DTO for the `program_semantics_relations_params_after_cursor_variant_2` wire shape."""
    relation_index: int = Field(alias='relationIndex', description='Wire value `relationIndex`.')
    relation_kind: int = Field(alias='relationKind', description='Wire value `relationKind`.')

class ProgramSemanticsRelationsResult(WireModel):
    """Typed DTO for the `program_semantics_relations_result` wire shape."""
    direction: Literal['incoming', 'outgoing'] = Field(alias='direction', description='Wire value `direction`.')
    function_key: str = Field(alias='functionKey', description='Wire value `functionKey`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    local_id: str | int = Field(alias='localId', description='Wire value `localId`.')
    next_cursor: None | ProgramSemanticsRelationsResultNextCursorVariant2 = Field(alias='nextCursor', description='Wire value `nextCursor`.')
    node_kind: Literal['operation', 'value', 'global_memory', 'implicit_entry_port'] = Field(alias='nodeKind', description='Wire value `nodeKind`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    relations: list[ProgramSemanticsRelationsResultRelationsItem] = Field(alias='relations', description='Wire value `relations`.')

class ProgramSemanticsRelationsResultNextCursorVariant2(WireModel):
    """Typed DTO for the `program_semantics_relations_result_next_cursor_variant_2` wire shape."""
    relation_index: int = Field(alias='relationIndex', description='Wire value `relationIndex`.')
    relation_kind: int = Field(alias='relationKind', description='Wire value `relationKind`.')

class ProgramSemanticsRelationsResultRelationsItem(WireModel):
    """Typed DTO for the `program_semantics_relations_result_relations_item` wire shape."""
    boundary: None | ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='boundary', description='Wire value `boundary`.')
    byte_displacement: None | int = Field(alias='byteDisplacement', description='Wire value `byteDisplacement`.')
    certainty: Literal['unknown', 'may', 'must', 'hypothesis'] = Field(alias='certainty', description='Wire value `certainty`.')
    context_id: None | int = Field(alias='contextId', description='Wire value `contextId`.')
    destination: ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='destination', description='Wire value `destination`.')
    destination_bits: None | ProgramSemanticsRelationsResultRelationsItemDestinationBitsVariant2 = Field(alias='destinationBits', description='Wire value `destinationBits`.')
    environment_contract_id: int = Field(alias='environmentContractId', description='Wire value `environmentContractId`.')
    guard: str = Field(alias='guard', description='Wire value `guard`.')
    kind: Literal['computed_dependency', 'exact_bits', 'same_object', 'may_alias', 'subobject', 'points_to', 'same_type', 'compatible_type', 'semantic_tag', 'call_argument', 'call_return', 'phi_alternative', 'memory_value', 'address_expression', 'semantic_quantity', 'external_callback_capture', 'external_callback_event', 'type_assignability'] = Field(alias='kind', description='Wire value `kind`.')
    kind_id: int = Field(alias='kindId', description='Wire value `kindId`.')
    proof_item_count: int = Field(alias='proofItemCount', description='Wire value `proofItemCount`.')
    relation_index: int = Field(alias='relationIndex', description='Wire value `relationIndex`.')
    source: ProgramSemanticsGroupFieldsResultFieldsItemOperationReference = Field(alias='source', description='Wire value `source`.')
    source_bits: None | ProgramSemanticsRelationsResultRelationsItemSourceBitsVariant2 = Field(alias='sourceBits', description='Wire value `sourceBits`.')
    support_bundle_count: int = Field(alias='supportBundleCount', description='Wire value `supportBundleCount`.')
    support_bundles_complete: Literal[False, True] = Field(alias='supportBundlesComplete', description='Wire value `supportBundlesComplete`.')
    support_occurrence_count: int = Field(alias='supportOccurrenceCount', description='Wire value `supportOccurrenceCount`.')
    transformation: str = Field(alias='transformation', description='Wire value `transformation`.')
    transformation_id: int = Field(alias='transformationId', description='Wire value `transformationId`.')

class ProgramSemanticsRelationsResultRelationsItemDestinationBitsVariant2(WireModel):
    """Typed DTO for the `program_semantics_relations_result_relations_item_destination_bits_variant_2` wire shape."""
    begin_bit: int = Field(alias='beginBit', description='Wire value `beginBit`.')
    end_bit: int = Field(alias='endBit', description='Wire value `endBit`.')

class ProgramSemanticsRelationsResultRelationsItemSourceBitsVariant2(WireModel):
    """Typed DTO for the `program_semantics_relations_result_relations_item_source_bits_variant_2` wire shape."""
    begin_bit: int = Field(alias='beginBit', description='Wire value `beginBit`.')
    end_bit: int = Field(alias='endBit', description='Wire value `endBit`.')

class ProgramSemanticsTagsParams(WireModel):
    """Typed DTO for the `program_semantics_tags_params` wire shape."""
    after_assignment_index: None | str | int | None = Field(default=None, alias='afterAssignmentIndex', description='Wire value `afterAssignmentIndex`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    tag: None | str | None = Field(default=None, alias='tag', description='Wire value `tag`.')

class ProgramSemanticsTagsResult(WireModel):
    """Typed DTO for the `program_semantics_tags_result` wire shape."""
    assignments: list[ProgramSemanticsTagsResultAssignmentsItem] = Field(alias='assignments', description='Wire value `assignments`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    next_assignment_index: None | str | int = Field(alias='nextAssignmentIndex', description='Wire value `nextAssignmentIndex`.')
    overlay_id: None = Field(alias='overlayId', description='Wire value `overlayId`.')
    psm_generation_id: str = Field(alias='psmGenerationId', description='Wire value `psmGenerationId`.')
    reader_pin: None | ProgramAnalysisDfgFunctionsParamsReaderPinVariant2 | None = Field(default=None, alias='readerPin', description='Wire value `readerPin`.')
    source: str = Field(alias='source', description='Wire value `source`.')

class ProgramSemanticsTagsResultAssignmentsItem(WireModel):
    """Typed DTO for the `program_semantics_tags_result_assignments_item` wire shape."""
    assignment_index: str | int = Field(alias='assignmentIndex', description="Stable zero-based position in the immutable snapshot's assignment table.")
    context_id: int = Field(alias='contextId', description='UINT32_MAX means the assignment applies across all execution contexts.')
    semantic_domain: int = Field(alias='semanticDomain', description='Wire value `semanticDomain`.')
    strength: Literal['unknown', 'may', 'must', 'hypothesis'] = Field(alias='strength', description='Wire value `strength`.')
    tag: str = Field(alias='tag', description='Wire value `tag`.')

class ProjectCreateParams(WireModel):
    """Typed DTO for the `project_create_params` wire shape."""
    project: WorkspaceInitializeParamsProject = Field(alias='project', description='Wire value `project`.')

class ProjectMigrateParams(WireModel):
    """Typed DTO for the `project_migrate_params` wire shape."""
    destination_path: str = Field(alias='destinationPath', description='New destination directory; existing ReCode metadata is never overwritten.')
    format_id: str = Field(alias='formatId', description='Cataloged backend provider identity; the server rejects unknown values.')
    project_name: str | None = Field(default=None, alias='projectName', description='Optional display name for the resulting project; omitted names come from source metadata.')
    source_path: str = Field(alias='sourcePath', description='User-selected source file or directory; provider validation checks its actual format.')

class ProjectMigrateResult(WireModel):
    """Typed DTO for the `project_migrate_result` wire shape."""
    manifest: ProjectMigrateResultManifest = Field(alias='manifest', description='Source identity and provider-neutral imported entity summary.')
    project: WorkspaceInitializeParamsProject = Field(alias='project', description='New project descriptor, which is ready for normal ReCode workspace loading.')
    storage: ProjectMigrateResultStorage = Field(alias='storage', description='Measured durable storage footprint after the event and projection commit.')

class ProjectMigrateResultManifest(WireModel):
    """Typed DTO for the `project_migrate_result_manifest` wire shape."""
    entities: list[NotificationsNextResultEventsItemVariant5ParamsEntitiesItem] = Field(alias='entities', description='Final progress rows retained for the completion report.')
    entity_counts: ProjectMigrateResultManifestEntityCounts = Field(alias='entityCounts', description='Exact imported record count for each normalized entity family.')
    format_id: str = Field(alias='formatId', description='Provider format identity that generated the normalized snapshot.')
    metadata: ProjectMigrateResultManifestMetadata = Field(alias='metadata', description='Provider metadata retained with the imported source snapshot.')
    source_name: str = Field(alias='sourceName', description='Display name taken from the migrated program where available.')
    source_snapshot_id: str = Field(alias='sourceSnapshotId', description='Provider digest or stable source identity retained with the import event.')

class ProjectMigrateResultManifestEntityCounts(WireModel):
    """Typed DTO for the `project_migrate_result_manifest_entity_counts` wire shape."""
    pass

class ProjectMigrateResultManifestMetadata(WireModel):
    """Typed DTO for the `project_migrate_result_manifest_metadata` wire shape."""
    pass

class ProjectMigrateResultStorage(WireModel):
    """Typed DTO for the `project_migrate_result_storage` wire shape."""
    events_log_bytes: int = Field(alias='eventsLogBytes', description='Durable append-only project event log size.')
    object_store_bytes: int = Field(alias='objectStoreBytes', description='Total immutable project object-store size.')
    project_bytes: int = Field(alias='projectBytes', description='Total measured `.recode` project data size.')
    projection_bytes: int = Field(alias='projectionBytes', description='SQLite projections and their active WAL/SHM files.')
    snapshot_bytes: int = Field(alias='snapshotBytes', description='Uncompressed normalized source snapshot bytes stored in the object store.')
    snapshot_stored_bytes: int = Field(alias='snapshotStoredBytes', description='Physical object bytes after storage compression.')

class ProjectMigrationFormatsResult2(WireModel):
    """Typed DTO for the `project_migration_formats_result_2` wire shape."""
    formats: list[ProjectMigrationFormatsResult2FormatsItem] = Field(alias='formats', description='Formats currently registered by the backend composition root.')

class ProjectMigrationFormatsResult2FormatsItem(WireModel):
    """Typed DTO for the `project_migration_formats_result_2_formats_item` wire shape."""
    display_name: str = Field(alias='displayName', description='Human-readable application and format label shown in the migration dialog.')
    extensions: list[str] = Field(alias='extensions', description='Filename suffixes offered by native file pickers; backend validation remains authoritative.')
    id: str = Field(alias='id', description='Stable format identity sent back to `project/migrate`.')
    source_kinds: list[Literal['file', 'directory']] = Field(alias='sourceKinds', description='Filesystem source kinds accepted by the registered migrator.')

class RuntimePatchCreateTestsParams(WireModel):
    """Typed DTO for the `runtime_patch_create_tests_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')

class RuntimePatchCreateTestsResult2(WireModel):
    """Typed DTO for the `runtime_patch_create_tests_result_2` wire shape."""
    adapter_path: str = Field(alias='adapterPath', description='Wire value `adapterPath`.')
    created_adapter: Literal[False, True] = Field(alias='createdAdapter', description='Wire value `createdAdapter`.')
    created_source: Literal[False, True] = Field(alias='createdSource', description='Wire value `createdSource`.')
    source_path: str = Field(alias='sourcePath', description='Wire value `sourcePath`.')

class RuntimePatchEditFunctionParams(WireModel):
    """Typed DTO for the `runtime_patch_edit_function_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    implementation: Literal['replacement', 'hook-only'] | None = Field(default=None, alias='implementation', description='Omit on the first call to learn whether the user must select an implementation style.')

class RuntimePatchEditFunctionResult2(WireModel):
    """Typed DTO for the `runtime_patch_edit_function_result_2` wire shape."""
    canonical_header_path: str = Field(alias='canonicalHeaderPath', description='Wire value `canonicalHeaderPath`.')
    canonical_source_path: str = Field(alias='canonicalSourcePath', description='Wire value `canonicalSourcePath`.')
    created_header: Literal[False, True] = Field(alias='createdHeader', description='Wire value `createdHeader`.')
    created_source: Literal[False, True] = Field(alias='createdSource', description='Wire value `createdSource`.')
    header_path: str = Field(alias='headerPath', description='Wire value `headerPath`.')
    source_path: str = Field(alias='sourcePath', description='Wire value `sourcePath`.')
    status: Literal['implementation-required', 'existing', 'created'] = Field(alias='status', description='Wire value `status`.')

class SearchDeleteParams(WireModel):
    """Typed DTO for the `search_delete_params` wire shape."""
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: Literal['functions', 'fields', 'globals', 'types', 'strings', 'bookmarks', 'breakpoints', 'namespaces'] = Field(alias='kind', description='Wire value `kind`.')

class SearchDeleteResult(WireModel):
    """Typed DTO for the `search_delete_result` wire shape."""
    deleted_id: str = Field(alias='deletedId', description='Wire value `deletedId`.')

class SearchGlobalParams(WireModel):
    """Typed DTO for the `search_global_params` wire shape."""
    category_filter: Literal['functions', 'fields', 'all', 'globals', 'types', 'strings', 'bookmarks', 'breakpoints', 'namespaces', 'export', 'import', 'internal', 'primitive', 'struct', 'enum', 'typedef', 'pointer', 'array', 'function-signature', 'field'] | None = Field(default=None, alias='categoryFilter', description='Restricts the first page to a selected function/type subtype.')
    cursor: SearchGlobalParamsCursor | None = Field(default=None, alias='cursor', description='Keyset cursor copied from the last result returned for this group.')
    filter: Literal['functions', 'fields', 'all', 'globals', 'types', 'strings', 'bookmarks', 'breakpoints', 'namespaces'] = Field(alias='filter', description='Wire value `filter`.')
    limit: int | None = Field(default=None, alias='limit', description='Rows requested for each group; the backend applies a hard maximum.')
    page_category: Literal['functions', 'fields', 'globals', 'types', 'strings', 'bookmarks', 'breakpoints', 'namespaces', 'export', 'import', 'internal', 'primitive', 'struct', 'enum', 'typedef', 'pointer', 'array', 'function-signature', 'field'] | None = Field(default=None, alias='pageCategory', description='Requests a subsequent page for one visual result group.')
    query: str = Field(alias='query', description='Wire value `query`.')
    request_id: str = Field(alias='requestId', description='Wire value `requestId`.')
    type_picker: Literal[False, True] | None = Field(default=None, alias='typePicker', description="Returns one bounded type-only page for native or inline type pickers. Requires filter='types'.")

class SearchGlobalParamsCursor(WireModel):
    """Typed DTO for the `search_global_params_cursor` wire shape."""
    id: str = Field(alias='id', description='Wire value `id`.')
    last_modified: int = Field(alias='lastModified', description='Wire value `lastModified`.')

class SearchGlobalResult(WireModel):
    """Typed DTO for the `search_global_result` wire shape."""
    category_counts: ProjectMigrateResultManifestEntityCounts = Field(alias='categoryCounts', description='Total matches for each pageable visual group, independent of the returned page.')
    is_complete: Literal[False, True] = Field(alias='isComplete', description='Wire value `isComplete`.')
    request_id: str = Field(alias='requestId', description='Wire value `requestId`.')
    results: list[SearchGlobalResultResultsItem] = Field(alias='results', description='Wire value `results`.')
    total_count: int = Field(alias='totalCount', description='Total matches for the active entity filter and subtype filter.')

class SearchGlobalResultResultsItem(WireModel):
    """Typed DTO for the `search_global_result_results_item` wire shape."""
    category: Literal['export', 'import', 'internal', 'primitive', 'struct', 'enum', 'typedef', 'pointer', 'array', 'function-signature', 'field'] | None = Field(default=None, alias='category', description='Optional subtype used to filter and group functions or types.')
    comment: str | None = Field(default=None, alias='comment', description='Wire value `comment`.')
    dependency_entity_id: str | None = Field(default=None, alias='dependencyEntityId', description='Stable reverse-index identity when it differs from the search/navigation identity, such as an address-backed global.')
    detail: str = Field(alias='detail', description='Wire value `detail`.')
    element_count: int | None = Field(default=None, alias='elementCount', description='Positive array extent when this search result describes an array type.')
    element_type_id: str | None = Field(default=None, alias='elementTypeId', description='Pointer/array relationship metadata included by the native type picker for expression resolution.')
    entity_kind: Literal['functions', 'fields', 'globals', 'types', 'strings', 'bookmarks', 'breakpoints', 'namespaces'] = Field(alias='entityKind', description='Mirrors `kind` for consumers that refer to result categories as entity kinds.')
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: Literal['functions', 'fields', 'globals', 'types', 'strings', 'bookmarks', 'breakpoints', 'namespaces'] = Field(alias='kind', description='Wire value `kind`.')
    last_modified: int | None = Field(default=None, alias='lastModified', description='Unix epoch milliseconds of the latest backend-recorded entity change.')
    name: str = Field(alias='name', description='Wire value `name`.')
    navigation: SearchGlobalResultResultsItemNavigationVariant1 | SearchGlobalResultResultsItemNavigationVariant2 | SearchGlobalResultResultsItemNavigationVariant3 = Field(alias='navigation', description='Wire value `navigation`.')
    parent_name: str | None = Field(default=None, alias='parentName', description='Wire value `parentName`.')
    read_only: Literal[False, True] | None = Field(default=None, alias='readOnly', description='Imported snapshot rows cannot be edited or deleted through native project actions.')

class SearchGlobalResultResultsItemNavigationVariant1(WireModel):
    """Typed DTO for the `search_global_result_results_item_navigation_variant_1` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    function_id: str | None = Field(default=None, alias='functionId', description='Stable function identity used to disambiguate aliases that resolve to the same listing address.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    search_correlation_id: str | None = Field(default=None, alias='searchCorrelationId', description='Frontend-only correlation token linking Global Search selection through listing reveal telemetry.')

class SearchGlobalResultResultsItemNavigationVariant2(WireModel):
    """Typed DTO for the `search_global_result_results_item_navigation_variant_2` wire shape."""
    column: int = Field(alias='column', description='Wire value `column`.')
    entity_id: str | None = Field(default=None, alias='entityId', description='Search entity resolved on demand so listing a large type page does not map every result file.')
    entity_type: Literal['field', 'type'] | None = Field(default=None, alias='entityType', description='Entity discriminator passed to the source map when this target represents a type or field.')
    file: str = Field(alias='file', description='Wire value `file`.')
    generated_file_relative_path: str | None = Field(default=None, alias='generatedFileRelativePath', description='Indexed project-relative generated file used to scope the deferred source-map lookup.')
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    line: int = Field(alias='line', description='Wire value `line`.')

class SearchGlobalResultResultsItemNavigationVariant3(WireModel):
    """Typed DTO for the `search_global_result_results_item_navigation_variant_3` wire shape."""
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    namespace_id: str = Field(alias='namespaceId', description='Stable namespace identity used by the current search result.')

class SourceCollectStructureMethodsParams(WireModel):
    """Typed DTO for the `source_collect_structure_methods_params` wire shape."""
    relative_path: str | None = Field(default=None, alias='relativePath', description='Optional generated header path relative to `recode/`; the matching `.cpp` file is placed beside it.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')

class SourceDependentsParams(WireModel):
    """Typed DTO for the `source_dependents_params` wire shape."""
    after_source_file: SourceDependentsParamsAfterSourceFile | None = Field(default=None, alias='afterSourceFile', description='Wire value `afterSourceFile`.')
    entity_id: str | None = Field(default=None, alias='entityId', description='Stable reverse-index identity or include path; provide this or entityName.')
    entity_kind: Literal['function', 'other', 'globalSymbol', 'dataType', 'structureField', 'enumValue', 'functionParameter', 'functionReturn', 'memoryRegion', 'callTarget', 'namespaceId', 'includeFile'] = Field(alias='entityKind', description='`includeFile` uses a project-relative generated-file path here and does not support entityName.')
    entity_name: str | None = Field(default=None, alias='entityName', description='Exact current entity name resolved by the backend; not supported for includeFile.')
    facet: str | None = Field(default=None, alias='facet', description='Wire value `facet`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')

class SourceDependentsParamsAfterSourceFile(WireModel):
    """Typed DTO for the `source_dependents_params_after_source_file` wire shape."""
    file_id: str = Field(alias='fileId', description='Wire value `fileId`.')

class SourceDependentsResult(WireModel):
    """Typed DTO for the `source_dependents_result` wire shape."""
    entity_id: str = Field(alias='entityId', description='Canonical stable identity for semantic entities, or the requested path for includeFile.')
    entity_kind: Literal['function', 'other', 'globalSymbol', 'dataType', 'structureField', 'enumValue', 'functionParameter', 'functionReturn', 'memoryRegion', 'callTarget', 'namespaceId', 'includeFile'] = Field(alias='entityKind', description='Wire value `entityKind`.')
    incomplete_source_files: int = Field(alias='incompleteSourceFiles', description='Wire value `incompleteSourceFiles`.')
    next_cursor: None | SourceDependentsParamsAfterSourceFile = Field(alias='nextCursor', description='Wire value `nextCursor`.')
    pending_source_files: int = Field(alias='pendingSourceFiles', description='Wire value `pendingSourceFiles`.')
    source_files: list[SourceDependentsResultSourceFilesItem] = Field(alias='sourceFiles', description='Wire value `sourceFiles`.')

class SourceDependentsResultSourceFilesItem(WireModel):
    """Typed DTO for the `source_dependents_result_source_files_item` wire shape."""
    file_id: str = Field(alias='fileId', description='Wire value `fileId`.')
    relative_path: str = Field(alias='relativePath', description='Current project-relative path from the persisted source-file snapshot.')

class SourceEntityLocationSetParams(WireModel):
    """Typed DTO for the `source_entity_location_set_params` wire shape."""
    entity_id: str = Field(alias='entityId', description='Wire value `entityId`.')
    entity_kind: Literal['function', 'type', 'global'] = Field(alias='entityKind', description='Wire value `entityKind`.')
    relative_path: str = Field(alias='relativePath', description='Wire value `relativePath`.')
    role: Literal['declaration', 'definition'] = Field(alias='role', description='Wire value `role`.')

class SourceFileGetParams(WireModel):
    """Typed DTO for the `source_file_get_params` wire shape."""
    file_id: str | None = Field(default=None, alias='fileId', description='Wire value `fileId`.')
    relative_path: str | None = Field(default=None, alias='relativePath', description='Wire value `relativePath`.')

class SourceFileGetResult(WireModel):
    """Typed DTO for the `source_file_get_result` wire shape."""
    absolute_path: str = Field(alias='absolutePath', description='Wire value `absolutePath`.')
    file_id: str = Field(alias='fileId', description='Wire value `fileId`.')
    group_by_namespace: Literal[False, True] = Field(alias='groupByNamespace', description='Wire value `groupByNamespace`.')
    kind: Literal['header', 'implementation'] = Field(alias='kind', description='Wire value `kind`.')
    members: list[WorkspaceInitializeResultFilesItemMembersItem] = Field(alias='members', description='Wire value `members`.')
    namespace_order: list[str] = Field(alias='namespaceOrder', description='Wire value `namespaceOrder`.')
    order_mode: Literal['automatic', 'manual'] = Field(alias='orderMode', description='Wire value `orderMode`.')
    readonly: bool = Field(alias='readonly', description='Wire value `readonly`.')
    relative_path: str = Field(alias='relativePath', description='Wire value `relativePath`.')
    revision: int = Field(alias='revision', description='Wire value `revision`.')
    sort_key: str = Field(alias='sortKey', description='Wire value `sortKey`.')

class SourceFileLayoutSetParams(WireModel):
    """Typed DTO for the `source_file_layout_set_params` wire shape."""
    expected_revision: int | None = Field(default=None, alias='expectedRevision', description='Wire value `expectedRevision`.')
    file_id: str = Field(alias='fileId', description='Wire value `fileId`.')
    group_by_namespace: Literal[False, True] | None = Field(default=None, alias='groupByNamespace', description='Wire value `groupByNamespace`.')
    member_order: list[SourceFileLayoutSetParamsMemberOrderItem] | None = Field(default=None, alias='memberOrder', description='Wire value `memberOrder`.')
    namespace_order: list[str] | None = Field(default=None, alias='namespaceOrder', description='Wire value `namespaceOrder`.')
    order_mode: Literal['automatic', 'manual'] | None = Field(default=None, alias='orderMode', description='Wire value `orderMode`.')
    sort_key: Literal['name'] | None = Field(default=None, alias='sortKey', description='Wire value `sortKey`.')

class SourceFileLayoutSetParamsMemberOrderItem(WireModel):
    """Typed DTO for the `source_file_layout_set_params_member_order_item` wire shape."""
    entity_id: str = Field(alias='entityId', description='Wire value `entityId`.')
    entity_kind: Literal['function', 'type', 'global'] = Field(alias='entityKind', description='Wire value `entityKind`.')
    role: Literal['declaration', 'definition'] = Field(alias='role', description='Wire value `role`.')

class SourceFileSearchParams(WireModel):
    """Typed DTO for the `source_file_search_params` wire shape."""
    after_path: str | None = Field(default=None, alias='afterPath', description='Wire value `afterPath`.')
    kind: Literal['header', 'implementation'] | None = Field(default=None, alias='kind', description='Wire value `kind`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    path_prefix: str | None = Field(default=None, alias='pathPrefix', description='Wire value `pathPrefix`.')

class SourceFileSearchResult(WireModel):
    """Typed DTO for the `source_file_search_result` wire shape."""
    files: list[SourceFileSearchResultFilesItem] = Field(alias='files', description='Wire value `files`.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Wire value `hasMore`.')
    next_after_path: None | str = Field(alias='nextAfterPath', description='Wire value `nextAfterPath`.')

class SourceFileSearchResultFilesItem(WireModel):
    """Typed DTO for the `source_file_search_result_files_item` wire shape."""
    file_id: str = Field(alias='fileId', description='Wire value `fileId`.')
    kind: Literal['header', 'implementation'] = Field(alias='kind', description='Wire value `kind`.')
    relative_path: str = Field(alias='relativePath', description='Wire value `relativePath`.')

class SourceMapParams(WireModel):
    """Typed DTO for the `source_map_params` wire shape."""
    document_path: str = Field(alias='documentPath', description='Wire value `documentPath`.')
    function_id: str | None = Field(default=None, alias='functionId', description='Limits function source mapping to one indexed function for deferred large-project source inventories.')
    function_ids: list[str] | None = Field(default=None, alias='functionIds', description='Maps at most 64 function members from one generated file with one indexed snapshot batch.')
    generated_file_relative_path: str | None = Field(default=None, alias='generatedFileRelativePath', description='Limits generated-source lookup to one indexed generated header when navigating a selected search result.')
    global_declaration_text: str | None = Field(default=None, alias='globalDeclarationText', description='One bounded declaration line supplied with globalId to avoid scanning a large header from byte zero.')
    global_id: str | None = Field(default=None, alias='globalId', description='Limits global source mapping to one indexed declaration for deferred large-project source inventories.')
    global_line: int | None = Field(default=None, alias='globalLine', description='Zero-based line for a selected global when the caller already has its open document.')
    include_global_entries: Literal[False, True] | None = Field(default=None, alias='includeGlobalEntries', description='Omits global entries when the caller is paging function members from a shared file.')
    include_high_pcode_source_nodes: Literal[False, True] | None = Field(default=None, alias='includeHighPcodeSourceNodes', description='Includes native C markup to High P-Code links for editor selection navigation.')

class SourceMapResult(WireModel):
    """Typed DTO for the `source_map_result` wire shape."""
    document_path: str = Field(alias='documentPath', description='Wire value `documentPath`.')
    entries: list[SourceMapResultEntriesItem] = Field(alias='entries', description='Wire value `entries`.')
    high_pcode_source_nodes: list[SourceMapResultHighPcodeSourceNodesItem] | None = Field(default=None, alias='highPcodeSourceNodes', description='Native decompiler token spans used to resolve C selections to High P-Code nodes.')
    instruction_coverage_mappings: list[SourceMapResultInstructionCoverageMappingsItem] | None = Field(default=None, alias='instructionCoverageMappings', description='Debugger-only statement anchors for instructions that have no semantic source mapping.')
    instruction_mappings: list[SourceMapResultInstructionMappingsItem] = Field(alias='instructionMappings', description='Wire value `instructionMappings`.')
    source_version: int = Field(alias='sourceVersion', description='Wire value `sourceVersion`.')

class SourceMapResultEntriesItem(WireModel):
    """Typed DTO for the `source_map_result_entries_item` wire shape."""
    bit_size: int | None = Field(default=None, alias='bitSize', description='Current width in bits when this entry maps a bit-field width token.')
    comment: str | None = Field(default=None, alias='comment', description='Current comment value when this entry maps an editable generated comment.')
    definition_type_id: str | None = Field(default=None, alias='definitionTypeId', description="Concrete type identity behind an editable global declaration's pointer or array spelling.")
    definition_type_path: str | None = Field(default=None, alias='definitionTypePath', description='Project-relative generated header that owns definitionTypeId, resolved through SQLite membership.')
    edit_target: Literal['name', 'value', 'type', 'comment', 'bit-size', 'prototype', 'calling-convention'] | None = Field(default=None, alias='editTarget', description='Selects the in-place F2 operation for the exact generated token.')
    entity_id: str = Field(alias='entityId', description='Wire value `entityId`.')
    entity_type: Literal['function', 'field', 'type', 'namespace', 'global', 'parameter', 'local', 'type-parameter', 'enum-value'] = Field(alias='entityType', description='Wire value `entityType`.')
    field_id: str | None = Field(default=None, alias='fieldId', description='Wire value `fieldId`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    namespace_id: str | None = Field(default=None, alias='namespaceId', description='Stable identity behind a generated namespace declaration.')
    namespace_path: str | None = Field(default=None, alias='namespacePath', description='Current canonical namespace path behind an emitted namespace identifier.')
    owner_type_id: str | None = Field(default=None, alias='ownerTypeId', description='Wire value `ownerTypeId`.')
    parent_type_id: str | None = Field(default=None, alias='parentTypeId', description='Wire value `parentTypeId`.')
    range: SourceMapResultEntriesItemRange = Field(alias='range', description='Wire value `range`.')
    type_id: str | None = Field(default=None, alias='typeId', description='Wire value `typeId`.')
    type_kind: str | None = Field(default=None, alias='typeKind', description='Canonical type category used by type declaration CodeLens actions.')
    value: str | None = Field(default=None, alias='value', description='Current signed decimal enum literal for a mapped editable numeric value token.')

class SourceMapResultEntriesItemRange(WireModel):
    """Typed DTO for the `source_map_result_entries_item_range` wire shape."""
    end_character: int = Field(alias='endCharacter', description='Wire value `endCharacter`.')
    end_line: int = Field(alias='endLine', description='Wire value `endLine`.')
    start_character: int = Field(alias='startCharacter', description='Wire value `startCharacter`.')
    start_line: int = Field(alias='startLine', description='Wire value `startLine`.')

class SourceMapResultHighPcodeSourceNodesItem(WireModel):
    """Typed DTO for the `source_map_result_high_pcode_source_nodes_item` wire shape."""
    element: str = Field(alias='element', description='Wire value `element`.')
    id: int = Field(alias='id', description='Stable Clang markup identity for this one decompilation result.')
    operation_ids: list[str] = Field(alias='operationIds', description='Native operations associated with the nearest enclosing C statement.')
    parent_id: int | None = Field(default=None, alias='parentId', description='Wire value `parentId`.')
    primary_operation_id: str | None = Field(default=None, alias='primaryOperationId', description='Exact P-Code operation anchor emitted by the native decompiler, when available.')
    range: SourceMapResultEntriesItemRange = Field(alias='range', description='Wire value `range`.')
    selectable: Literal[False, True] = Field(alias='selectable', description='Wire value `selectable`.')
    value_id: str | None = Field(default=None, alias='valueId', description='SSA value referenced by a variable/value markup token, when present.')

class SourceMapResultInstructionCoverageMappingsItem(WireModel):
    """Typed DTO for the `source_map_result_instruction_coverage_mappings_item` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    range: SourceMapResultEntriesItemRange = Field(alias='range', description='Wire value `range`.')

class SourceMapResultInstructionMappingsItem(WireModel):
    """Typed DTO for the `source_map_result_instruction_mappings_item` wire shape."""
    addresses: list[str] = Field(alias='addresses', description='Wire value `addresses`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    range: SourceMapResultEntriesItemRange = Field(alias='range', description='Wire value `range`.')

class SourceRefreshEntityParams(WireModel):
    """Typed DTO for the `source_refresh_entity_params` wire shape."""
    ensure_only: Literal[False, True] | None = Field(default=None, alias='ensureOnly', description='Ensures one selected function has generated source; an existing `.cpp` file is left untouched and not requeued.')
    entity_id: str = Field(alias='entityId', description='Wire value `entityId`.')

class SourceRenameNamespaceParams(WireModel):
    """Typed DTO for the `source_rename_namespace_params` wire shape."""
    document_path: str = Field(alias='documentPath', description='Generated type header that contains the selected namespace token.')
    function_id: str | None = Field(default=None, alias='functionId', description='Selected grouped function whose namespace wrapper contains the token.')
    namespace_id: str = Field(alias='namespaceId', description='Stable identity reported by the source map; current spelling is presentation only.')
    new_name: str = Field(alias='newName', description='Wire value `newName`.')

class SourceRenameSymbolParams(WireModel):
    """Typed DTO for the `source_rename_symbol_params` wire shape."""
    new_name: str = Field(alias='newName', description='Complete `namespace::name` for functions, globals, and types; member/local names remain leaf identifiers.')
    owner_type_id: str | None = Field(default=None, alias='ownerTypeId', description='Exact owning data type for one field, enum value, or signature parameter.')
    symbol_id: str = Field(alias='symbolId', description='Wire value `symbolId`.')

class SourceResolveAddressParams(WireModel):
    """Typed DTO for the `source_resolve_address_params` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')

class SourceResolveAddressResultVariant2(WireModel):
    """Typed DTO for the `source_resolve_address_result_variant_2` wire shape."""
    address: str = Field(alias='address', description='Wire value `address`.')
    document_path: str = Field(alias='documentPath', description='Wire value `documentPath`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    line: int = Field(alias='line', description='Wire value `line`.')
    range: SourceMapResultEntriesItemRange = Field(alias='range', description='Wire value `range`.')

class SourceResolveSymbolParams(WireModel):
    """Typed DTO for the `source_resolve_symbol_params` wire shape."""
    character: int = Field(alias='character', description='Wire value `character`.')
    document_path: str = Field(alias='documentPath', description='Wire value `documentPath`.')
    global_declaration_text: str | None = Field(default=None, alias='globalDeclarationText', description='Optional current declaration line avoids seeking from the start of a large generated global header.')
    global_id: str | None = Field(default=None, alias='globalId', description='Optional stable global marker lets the backend resolve one declaration without mapping the full header.')
    line: int = Field(alias='line', description='Wire value `line`.')

class SourceResolveSymbolResultVariant2(WireModel):
    """Typed DTO for the `source_resolve_symbol_result_variant_2` wire shape."""
    bit_size: int | None = Field(default=None, alias='bitSize', description='Current width in bits for an editable bit-field width token.')
    comment: str | None = Field(default=None, alias='comment', description='Wire value `comment`.')
    definition_type_id: str | None = Field(default=None, alias='definitionTypeId', description="Concrete type identity behind an editable global declaration's pointer or array spelling.")
    definition_type_path: str | None = Field(default=None, alias='definitionTypePath', description='Project-relative generated header that owns definitionTypeId, resolved through SQLite membership.')
    document_path: str = Field(alias='documentPath', description='Wire value `documentPath`.')
    edit_target: Literal['name', 'value', 'type', 'comment', 'bit-size', 'prototype', 'calling-convention'] | None = Field(default=None, alias='editTarget', description='Selects the in-place F2 operation for the exact token under the cursor.')
    entity_id: str = Field(alias='entityId', description='Wire value `entityId`.')
    entity_type: Literal['function', 'field', 'type', 'namespace', 'global', 'parameter', 'local', 'type-parameter', 'enum-value'] = Field(alias='entityType', description='Wire value `entityType`.')
    field_id: str | None = Field(default=None, alias='fieldId', description='Wire value `fieldId`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    namespace_id: str | None = Field(default=None, alias='namespaceId', description='Stable identity behind a generated namespace declaration.')
    namespace_path: str | None = Field(default=None, alias='namespacePath', description='Current canonical namespace path behind an emitted namespace identifier.')
    owner_type_id: str | None = Field(default=None, alias='ownerTypeId', description='Canonical child/type owner used when the visible token is not the entity ID.')
    parent_type_id: str | None = Field(default=None, alias='parentTypeId', description='Wire value `parentTypeId`.')
    range: SourceMapResultEntriesItemRange = Field(alias='range', description='Wire value `range`.')
    type_id: str | None = Field(default=None, alias='typeId', description='Wire value `typeId`.')
    type_kind: Literal['string', 'unknown', 'primitive', 'struct', 'enum', 'typedef', 'pointer', 'array', 'function-signature'] | None = Field(default=None, alias='typeKind', description='Data-type family of the owning declaration, used for typedef target edits.')
    value: str | None = Field(default=None, alias='value', description='Current enum literal or comment text for edit dialogs.')

class SourceSetBitFieldSizeParams(WireModel):
    """Typed DTO for the `source_set_bit_field_size_params` wire shape."""
    bit_size: int = Field(alias='bitSize', description='Wire value `bitSize`.')
    owner_type_id: str | None = Field(default=None, alias='ownerTypeId', description='Exact owning structure identity used to load one descriptor instead of searching the project type catalog.')
    symbol_id: str = Field(alias='symbolId', description='Wire value `symbolId`.')

class SourceSetCommentParams(WireModel):
    """Typed DTO for the `source_set_comment_params` wire shape."""
    comment: str = Field(alias='comment', description='Wire value `comment`.')
    owner_type_id: str | None = Field(default=None, alias='ownerTypeId', description='Wire value `ownerTypeId`.')
    symbol_id: str = Field(alias='symbolId', description='Wire value `symbolId`.')

class SourceSetEnumValueParams(WireModel):
    """Typed DTO for the `source_set_enum_value_params` wire shape."""
    owner_type_id: str | None = Field(default=None, alias='ownerTypeId', description='Exact owning enum identity used to load one descriptor instead of searching the project type catalog.')
    symbol_id: str = Field(alias='symbolId', description='Wire value `symbolId`.')
    value: str = Field(alias='value', description='Wire value `value`.')

class SourceSetSymbolTypeParams(WireModel):
    """Typed DTO for the `source_set_symbol_type_params` wire shape."""
    owner_type_id: str | None = Field(default=None, alias='ownerTypeId', description='Wire value `ownerTypeId`.')
    symbol_id: str = Field(alias='symbolId', description='Wire value `symbolId`.')
    target_kind: Literal['typedef', 'field', 'global', 'parameter', 'local', 'return-type'] | None = Field(default=None, alias='targetKind', description='Wire value `targetKind`.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')

class SourceTreeParams(WireModel):
    """Typed DTO for the `source_tree_params` wire shape."""
    background_generation: Literal[False, True] | None = Field(default=None, alias='backgroundGeneration', description='Uses the background worker instead of waiting synchronously for full-project materialization.')
    generate_all: Literal[False, True] | None = Field(default=None, alias='generateAll', description='Explicitly requests every function source, bypassing the automatic 500-function project limit.')

class SymbolReferencesParams(WireModel):
    """Typed DTO for the `symbol_references_params` wire shape."""
    symbol_id: str = Field(alias='symbolId', description='Stable identity of the symbol whose generated source locations are requested.')

class SymbolReferencesResultItem(WireModel):
    """Typed DTO for the `symbol_references_result_item` wire shape."""
    document_path: str = Field(alias='documentPath', description='Wire value `documentPath`.')
    entity_id: str = Field(alias='entityId', description='Wire value `entityId`.')
    entity_type: Literal['function', 'field', 'type', 'namespace', 'global', 'parameter', 'local', 'type-parameter', 'enum-value'] = Field(alias='entityType', description='Wire value `entityType`.')
    is_declaration: Literal[False, True] = Field(alias='isDeclaration', description='Marks declaration and definition locations so editor references can honor includeDeclaration.')
    name: str = Field(alias='name', description='Wire value `name`.')
    range: SourceMapResultEntriesItemRange = Field(alias='range', description='Wire value `range`.')

class TaskQueueControlParams(WireModel):
    """Typed DTO for the `task_queue_control_params` wire shape."""
    action: Literal['pause', 'resume', 'stop', 'restart'] = Field(alias='action', description='Wire value `action`.')
    task_id: int = Field(alias='taskId', description='Wire value `taskId`.')

class TaskQueueControlResult(WireModel):
    """Typed DTO for the `task_queue_control_result` wire shape."""
    active_run_id: int = Field(alias='activeRunId', description='Wire value `activeRunId`.')
    current_run_id: int = Field(alias='currentRunId', description='Wire value `currentRunId`.')
    paused: Literal[False, True] = Field(alias='paused', description='Wire value `paused`.')
    progress_completed: int = Field(alias='progressCompleted', description='Wire value `progressCompleted`.')
    progress_total: int = Field(alias='progressTotal', description='Wire value `progressTotal`.')
    status: str = Field(alias='status', description='Wire value `status`.')
    task_id: int = Field(alias='taskId', description='Wire value `taskId`.')

class TaskQueueEnqueueFunctionsParams(WireModel):
    """Typed DTO for the `task_queue_enqueue_functions_params` wire shape."""
    force_native_decompilation: Literal[False, True] | None = Field(default=None, alias='forceNativeDecompilation', description='Recompute native artifacts even when a current artifact already exists; defaults to false.')
    function_ids: list[str] = Field(alias='functionIds', description='Unique or repeated stable function identities; imported/external functions are skipped.')
    republish_generated_source: Literal[False, True] | None = Field(default=None, alias='republishGeneratedSource', description='Restart terminal tasks to republish source from current durable artifacts; defaults to false.')

class TaskQueueEnqueueFunctionsResult(WireModel):
    """Typed DTO for the `task_queue_enqueue_functions_result` wire shape."""
    accepted_count: int = Field(alias='acceptedCount', description='Wire value `acceptedCount`.')
    queue: str = Field(alias='queue', description='Wire value `queue`.')
    skipped_external_count: int = Field(alias='skippedExternalCount', description='Wire value `skippedExternalCount`.')
    unknown_function_count: int = Field(alias='unknownFunctionCount', description='Wire value `unknownFunctionCount`.')

class TaskQueueListParams(WireModel):
    """Typed DTO for the `task_queue_list_params` wire shape."""
    after_task_id: int | None = Field(default=None, alias='afterTaskId', description='Wire value `afterTaskId`.')
    function_id_prefix: str | None = Field(default=None, alias='functionIdPrefix', description='Wire value `functionIdPrefix`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    query: str | None = Field(default=None, alias='query', description='Literal substring searched against persisted task names and metadata through SQLite.')
    status: Literal['cancelled', 'all', 'completed', 'failed', 'pending', 'running', 'retry_wait', 'superseded'] | None = Field(default=None, alias='status', description='Wire value `status`.')
    task_kind: Literal['decompile_function', 'source_refresh', 'regenerate_source_file'] | None = Field(default=None, alias='taskKind', description='Exact durable task handler kind: function artifacts, source refresh coordination, or one-file regeneration.')

class TaskQueueListResult(WireModel):
    """Typed DTO for the `task_queue_list_result` wire shape."""
    next_cursor: None | int = Field(alias='nextCursor', description='Wire value `nextCursor`.')
    queue: str = Field(alias='queue', description='Wire value `queue`.')
    tasks: list[TaskQueueListResultTasksItem] = Field(alias='tasks', description='Wire value `tasks`.')

class TaskQueueListResultTasksItem(WireModel):
    """Typed DTO for the `task_queue_list_result_tasks_item` wire shape."""
    attempt_count: int = Field(alias='attemptCount', description='Wire value `attemptCount`.')
    completed_at_ms: int = Field(alias='completedAtMs', description='Wire value `completedAtMs`.')
    created_at_ms: int = Field(alias='createdAtMs', description='Wire value `createdAtMs`.')
    entry_address: str | None = Field(default=None, alias='entryAddress', description='Wire value `entryAddress`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    function_name: str | None = Field(default=None, alias='functionName', description='Wire value `functionName`.')
    input_fingerprint: str | None = Field(default=None, alias='inputFingerprint', description='Wire value `inputFingerprint`.')
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    last_error: str | None = Field(default=None, alias='lastError', description='Wire value `lastError`.')
    last_run_completed_at_ms: int = Field(alias='lastRunCompletedAtMs', description='Unix timestamp in milliseconds when the newest logical run reached a terminal state, or zero.')
    last_run_started_at_ms: int = Field(alias='lastRunStartedAtMs', description='Unix timestamp in milliseconds when the newest logical run was first claimed by a worker, or zero.')
    last_run_status: str = Field(alias='lastRunStatus', description='State of the newest logical run selected by the durable task row.')
    lease_expires_at_ms: int = Field(alias='leaseExpiresAtMs', description='Wire value `leaseExpiresAtMs`.')
    operation_id: str | None = Field(default=None, alias='operationId', description='Unique per durable task so the task can open an isolated telemetry trace.')
    parent_task_id: int | None = Field(default=None, alias='parentTaskId', description='Wire value `parentTaskId`.')
    paused: Literal[False, True] | None = Field(default=None, alias='paused', description='Wire value `paused`.')
    persistent: Literal[False, True] | None = Field(default=None, alias='persistent', description='Wire value `persistent`.')
    progress_completed: int | None = Field(default=None, alias='progressCompleted', description='Wire value `progressCompleted`.')
    progress_total: int | None = Field(default=None, alias='progressTotal', description='Wire value `progressTotal`.')
    queue: str = Field(alias='queue', description='Wire value `queue`.')
    requested_revision: int = Field(alias='requestedRevision', description='Wire value `requestedRevision`.')
    result_key: str = Field(alias='resultKey', description='Wire value `resultKey`.')
    stage: str = Field(alias='stage', description='Wire value `stage`.')
    started_at_ms: int = Field(alias='startedAtMs', description='Wire value `startedAtMs`.')
    status: str = Field(alias='status', description='Wire value `status`.')
    task_id: int = Field(alias='taskId', description='Wire value `taskId`.')
    task_name: str = Field(alias='taskName', description='Human-readable task title persisted at task creation and included in SQLite search.')
    updated_at_ms: int = Field(alias='updatedAtMs', description='Wire value `updatedAtMs`.')
    worker_lane: str = Field(alias='workerLane', description='Wire value `workerLane`.')

class TaskQueueRunsParams(WireModel):
    """Typed DTO for the `task_queue_runs_params` wire shape."""
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    task_id: int = Field(alias='taskId', description='Wire value `taskId`.')

class TaskQueueRunsResult(WireModel):
    """Typed DTO for the `task_queue_runs_result` wire shape."""
    runs: list[TaskQueueRunsResultRunsItem] = Field(alias='runs', description='Wire value `runs`.')
    task_id: int = Field(alias='taskId', description='Wire value `taskId`.')

class TaskQueueRunsResultRunsItem(WireModel):
    """Typed DTO for the `task_queue_runs_result_runs_item` wire shape."""
    attempt_count: int = Field(alias='attemptCount', description='Wire value `attemptCount`.')
    completed_at_ms: int = Field(alias='completedAtMs', description='Wire value `completedAtMs`.')
    created_at_ms: int = Field(alias='createdAtMs', description='Wire value `createdAtMs`.')
    input_fingerprint: str = Field(alias='inputFingerprint', description='Wire value `inputFingerprint`.')
    last_error: str | None = Field(default=None, alias='lastError', description='Wire value `lastError`.')
    operation_id: str | None = Field(default=None, alias='operationId', description='Wire value `operationId`.')
    requested_revision: int = Field(alias='requestedRevision', description='Wire value `requestedRevision`.')
    result_key: str = Field(alias='resultKey', description='Wire value `resultKey`.')
    run_id: int = Field(alias='runId', description='Wire value `runId`.')
    started_at_ms: int = Field(alias='startedAtMs', description='Wire value `startedAtMs`.')
    status: str = Field(alias='status', description='Wire value `status`.')
    task_id: int = Field(alias='taskId', description='Wire value `taskId`.')

class TaskQueueStartDecompileAllResult(WireModel):
    """Typed DTO for the `task_queue_start_decompile_all_result` wire shape."""
    coalesced: Literal[False, True] = Field(alias='coalesced', description='Wire value `coalesced`.')
    new_run: Literal[False, True] = Field(alias='newRun', description='Wire value `newRun`.')
    queue: str = Field(alias='queue', description='Wire value `queue`.')
    task_id: int = Field(alias='taskId', description='Wire value `taskId`.')

class TaskQueueStatusResult(WireModel):
    """Typed DTO for the `task_queue_status_result` wire shape."""
    active_workers: int = Field(alias='activeWorkers', description='Wire value `activeWorkers`.')
    backfill: TaskQueueStatusResultBackfill | None = Field(default=None, alias='backfill', description='Wire value `backfill`.')
    concurrency_limit: int = Field(alias='concurrencyLimit', description='Wire value `concurrencyLimit`.')
    counts: TaskQueueStatusResultCounts = Field(alias='counts', description='Wire value `counts`.')
    decompilation_work: TaskQueueStatusResultDecompilationWork | None = Field(default=None, alias='decompilationWork', description='Wire value `decompilationWork`.')
    enabled: Literal[False, True] = Field(alias='enabled', description='Wire value `enabled`.')
    project_decompilation_task: None | TaskQueueStatusResultProjectDecompilationTaskVariant2 | None = Field(default=None, alias='projectDecompilationTask', description='Wire value `projectDecompilationTask`.')
    queue: str = Field(alias='queue', description='Wire value `queue`.')
    queue_revision: int = Field(alias='queueRevision', description='Wire value `queueRevision`.')

class TaskQueueStatusResultBackfill(WireModel):
    """Typed DTO for the `task_queue_status_result_backfill` wire shape."""
    cursor_function_id: str = Field(alias='cursorFunctionId', description='Wire value `cursorFunctionId`.')
    enumeration_complete: Literal[False, True] = Field(alias='enumerationComplete', description='Wire value `enumerationComplete`.')
    lease_active: Literal[False, True] = Field(alias='leaseActive', description='Wire value `leaseActive`.')
    project_revision: int = Field(alias='projectRevision', description='Wire value `projectRevision`.')
    registry_initialized: Literal[False, True] = Field(alias='registryInitialized', description='Wire value `registryInitialized`.')
    total_functions: int = Field(alias='totalFunctions', description='Wire value `totalFunctions`.')

class TaskQueueStatusResultCounts(WireModel):
    """Typed DTO for the `task_queue_status_result_counts` wire shape."""
    cancelled: int = Field(alias='cancelled', description='Wire value `cancelled`.')
    completed: int = Field(alias='completed', description='Wire value `completed`.')
    failed: int = Field(alias='failed', description='Wire value `failed`.')
    paused: int | None = Field(default=None, alias='paused', description='Wire value `paused`.')
    pending: int = Field(alias='pending', description='Wire value `pending`.')
    retry_wait: int = Field(alias='retryWait', description='Wire value `retryWait`.')
    running: int = Field(alias='running', description='Wire value `running`.')
    superseded: int = Field(alias='superseded', description='Wire value `superseded`.')

class TaskQueueStatusResultDecompilationWork(WireModel):
    """Typed DTO for the `task_queue_status_result_decompilation_work` wire shape."""
    eligible_functions: int = Field(alias='eligibleFunctions', description='Wire value `eligibleFunctions`.')
    indexed_revision: int = Field(alias='indexedRevision', description='Wire value `indexedRevision`.')
    pending_functions: int = Field(alias='pendingFunctions', description='Wire value `pendingFunctions`.')
    project_revision: int = Field(alias='projectRevision', description='Wire value `projectRevision`.')
    ready: Literal[False, True] = Field(alias='ready', description='Wire value `ready`.')

class TaskQueueStatusResultProjectDecompilationTaskVariant2(WireModel):
    """Typed DTO for the `task_queue_status_result_project_decompilation_task_variant_2` wire shape."""
    active_run_id: int = Field(alias='activeRunId', description='Wire value `activeRunId`.')
    current_run_id: int = Field(alias='currentRunId', description='Wire value `currentRunId`.')
    paused: Literal[False, True] = Field(alias='paused', description='Wire value `paused`.')
    progress_completed: int = Field(alias='progressCompleted', description='Wire value `progressCompleted`.')
    progress_total: int = Field(alias='progressTotal', description='Wire value `progressTotal`.')
    status: str = Field(alias='status', description='Wire value `status`.')
    task_id: int = Field(alias='taskId', description='Wire value `taskId`.')

class TraceAnalysisCollectParams(WireModel):
    """Typed DTO for the `trace_analysis_collect_params` wire shape."""
    granularity: Literal['function', 'bb'] = Field(alias='granularity', description='Wire value `granularity`.')
    trace_path: str = Field(alias='tracePath', description='Wire value `tracePath`.')

class TraceAnalysisCollectResult(WireModel):
    """Typed DTO for the `trace_analysis_collect_result` wire shape."""
    entry_count: int | None = Field(default=None, alias='entryCount', description='Number of address/count rows in the published output when completed.')
    kind: Literal['collect', 'execute_plan'] = Field(alias='kind', description='Work family: trace event collection or JSON AST evaluation.')
    message: str | None = Field(default=None, alias='message', description='Bounded actionable diagnostic included for failed or cancelled tasks.')
    output_path: str | None = Field(default=None, alias='outputPath', description='Absolute generic path published only after successful completion.')
    state: Literal['cancelled', 'queued', 'completed', 'failed', 'running'] = Field(alias='state', description='Current lifecycle state; terminal states are completed, failed, or cancelled.')
    task_id: str = Field(alias='taskId', description='Backend-local identity used to poll the task until it reaches a terminal state.')

class TraceAnalysisExecutePlanParams(WireModel):
    """Typed DTO for the `trace_analysis_execute_plan_params` wire shape."""
    plan_path: str = Field(alias='planPath', description='Wire value `planPath`.')

class TraceAnalysisTaskParams(WireModel):
    """Typed DTO for the `trace_analysis_task_params` wire shape."""
    task_id: str = Field(alias='taskId', description='Wire value `taskId`.')

class TraceRecorderProcessesResult(WireModel):
    """Typed DTO for the `trace_recorder_processes_result` wire shape."""
    processes: list[TraceRecorderProcessesResultProcessesItem] = Field(alias='processes', description='Wire value `processes`.')

class TraceRecorderProcessesResultProcessesItem(WireModel):
    """Typed DTO for the `trace_recorder_processes_result_processes_item` wire shape."""
    architecture: str = Field(alias='architecture', description='Wire value `architecture`.')
    elevated: None | bool | None = Field(default=None, alias='elevated', description='Wire value `elevated`.')
    executable: str = Field(alias='executable', description='Wire value `executable`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    process_id: int = Field(alias='processId', description='Wire value `processId`.')

class TraceRecorderProvidersParams(WireModel):
    """Typed DTO for the `trace_recorder_providers_params` wire shape."""
    provider_configuration: DebugLaunchParamsEnvironment | None = Field(default=None, alias='providerConfiguration', description='Wire value `providerConfiguration`.')

class TraceRecorderProvidersResult(WireModel):
    """Typed DTO for the `trace_recorder_providers_result` wire shape."""
    provider: TraceRecorderProvidersResultProvider = Field(alias='provider', description='Wire value `provider`.')

class TraceRecorderProvidersResultProvider(WireModel):
    """Typed DTO for the `trace_recorder_providers_result_provider` wire shape."""
    artifact_extension: str = Field(alias='artifactExtension', description='Wire value `artifactExtension`.')
    capabilities: list[TraceRecorderProvidersResultProviderCapabilitiesItem] = Field(alias='capabilities', description='Wire value `capabilities`.')
    description: str = Field(alias='description', description='Wire value `description`.')
    diagnostic_log_extension: str | None = Field(default=None, alias='diagnosticLogExtension', description='Optional companion diagnostic-log extension that the provider may create beside a trace.')
    health: Literal['unsupported', 'ready', 'notFound', 'requiresElevation', 'invalidConfiguration'] = Field(alias='health', description='Wire value `health`.')
    health_message: str = Field(alias='healthMessage', description='Wire value `healthMessage`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    label: str = Field(alias='label', description='Wire value `label`.')

class TraceRecorderProvidersResultProviderCapabilitiesItem(WireModel):
    """Typed DTO for the `trace_recorder_providers_result_provider_capabilities_item` wire shape."""
    advanced: Literal[False, True] = Field(alias='advanced', description='Wire value `advanced`.')
    choices: list[TraceRecorderProvidersResultProviderCapabilitiesItemChoicesItem] = Field(alias='choices', description='Wire value `choices`.')
    description: str = Field(alias='description', description='Wire value `description`.')
    group: str = Field(alias='group', description='Wire value `group`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    input_kind: Literal['number', 'path', 'none', 'toggle', 'choice', 'tokenList'] = Field(alias='inputKind', description='Wire value `inputKind`.')
    label: str = Field(alias='label', description='Wire value `label`.')
    maximum: int | None = Field(default=None, alias='maximum', description='Wire value `maximum`.')
    minimum: int | None = Field(default=None, alias='minimum', description='Wire value `minimum`.')
    support: Literal['unsupported', 'native', 'emulated'] = Field(alias='support', description='Wire value `support`.')

class TraceRecorderProvidersResultProviderCapabilitiesItemChoicesItem(WireModel):
    """Typed DTO for the `trace_recorder_providers_result_provider_capabilities_item_choices_item` wire shape."""
    description: str = Field(alias='description', description='Wire value `description`.')
    label: str = Field(alias='label', description='Wire value `label`.')
    value: str = Field(alias='value', description='Wire value `value`.')

class TraceRecorderStartParams(WireModel):
    """Typed DTO for the `trace_recorder_start_params` wire shape."""
    request: TraceRecorderValidateParamsRequest = Field(alias='request', description='Wire value `request`.')

class TraceRecorderStartResult(WireModel):
    """Typed DTO for the `trace_recorder_start_result` wire shape."""
    child_traces: list[str] = Field(alias='childTraces', description='Wire value `childTraces`.')
    completion_reason: Literal['cancelled', 'unspecified', 'manualStop', 'durationLimitReached', 'traceSizeLimitReached', 'targetExited', 'recorderFailed', 'backendShutdown'] = Field(alias='completionReason', description='Wire value `completionReason`.')
    diagnostic: str = Field(alias='diagnostic', description='Wire value `diagnostic`.')
    elapsed_ms: int = Field(alias='elapsedMs', description='Wire value `elapsedMs`.')
    maximum_duration_ms: None | int | None = Field(default=None, alias='maximumDurationMs', description='Wire value `maximumDurationMs`.')
    maximum_file_size_bytes: None | str | None = Field(default=None, alias='maximumFileSizeBytes', description='Wire value `maximumFileSizeBytes`.')
    output_trace: str = Field(alias='outputTrace', description='Wire value `outputTrace`.')
    provider_id: str = Field(alias='providerId', description='Wire value `providerId`.')
    retention_mode: Literal['full', 'rolling'] = Field(alias='retentionMode', description='Wire value `retentionMode`.')
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')
    size_bytes: str = Field(alias='sizeBytes', description='Wire value `sizeBytes`.')
    started_at_unix_ms: int = Field(alias='startedAtUnixMs', description='Wire value `startedAtUnixMs`.')
    state: Literal['cancelled', 'completed', 'failed', 'preparing', 'finalizing', 'idle', 'launching', 'attaching', 'initializing', 'recording', 'stopping'] = Field(alias='state', description='Wire value `state`.')
    target: TraceRecorderValidateParamsRequestTargetVariant1 | TraceRecorderValidateParamsRequestTargetVariant2 = Field(alias='target', description='Wire value `target`.')

class TraceRecorderStatusParams(WireModel):
    """Typed DTO for the `trace_recorder_status_params` wire shape."""
    session_id: str | None = Field(default=None, alias='sessionId', description='Wire value `sessionId`.')

class TraceRecorderStopParams(WireModel):
    """Typed DTO for the `trace_recorder_stop_params` wire shape."""
    session_id: str = Field(alias='sessionId', description='Wire value `sessionId`.')

class TraceRecorderTargetsResult(WireModel):
    """Typed DTO for the `trace_recorder_targets_result` wire shape."""
    default_output_directory: str | None = Field(default=None, alias='defaultOutputDirectory', description='Wire value `defaultOutputDirectory`.')
    targets: list[TraceRecorderTargetsResultTargetsItem] = Field(alias='targets', description='Wire value `targets`.')

class TraceRecorderTargetsResultTargetsItem(WireModel):
    """Typed DTO for the `trace_recorder_targets_result_targets_item` wire shape."""
    architecture: str = Field(alias='architecture', description='Wire value `architecture`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    path: str = Field(alias='path', description='Wire value `path`.')
    source: Literal['project', 'artifact'] = Field(alias='source', description='Wire value `source`.')

class TraceRecorderValidateParams(WireModel):
    """Typed DTO for the `trace_recorder_validate_params` wire shape."""
    request: TraceRecorderValidateParamsRequest = Field(alias='request', description='Wire value `request`.')

class TraceRecorderValidateParamsRequest(WireModel):
    """Typed DTO for the `trace_recorder_validate_params_request` wire shape."""
    keep_diagnostic_log: Literal[False, True] = Field(alias='keepDiagnosticLog', description='Controls whether a provider-created companion diagnostic log remains after capture.')
    maximum_duration_ms: None | int | None = Field(default=None, alias='maximumDurationMs', description='Wire value `maximumDurationMs`.')
    maximum_file_size_bytes: None | str | None = Field(default=None, alias='maximumFileSizeBytes', description='Wire value `maximumFileSizeBytes`.')
    module_filters: list[str] = Field(alias='moduleFilters', description='Wire value `moduleFilters`.')
    naming_strategy: Literal['explicit', 'numeric', 'timestamp'] = Field(alias='namingStrategy', description='Wire value `namingStrategy`.')
    output_directory: str = Field(alias='outputDirectory', description='Wire value `outputDirectory`.')
    provider_configuration: DebugLaunchParamsEnvironment = Field(alias='providerConfiguration', description='Wire value `providerConfiguration`.')
    record_children: Literal[False, True] = Field(alias='recordChildren', description='Wire value `recordChildren`.')
    retention_mode: Literal['full', 'rolling'] = Field(alias='retentionMode', description='Wire value `retentionMode`.')
    target: TraceRecorderValidateParamsRequestTargetVariant1 | TraceRecorderValidateParamsRequestTargetVariant2 = Field(alias='target', description='Wire value `target`.')
    trace_name: str = Field(alias='traceName', description='Wire value `traceName`.')

class TraceRecorderValidateParamsRequestTargetVariant1(WireModel):
    """Typed DTO for the `trace_recorder_validate_params_request_target_variant_1` wire shape."""
    arguments: list[str] = Field(alias='arguments', description='Wire value `arguments`.')
    environment: DebugLaunchParamsEnvironment | None = Field(default=None, alias='environment', description='Wire value `environment`.')
    executable: str = Field(alias='executable', description='Wire value `executable`.')
    inherit_environment: Literal[False, True] | None = Field(default=None, alias='inheritEnvironment', description='Wire value `inheritEnvironment`.')
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    working_directory: str | None = Field(default=None, alias='workingDirectory', description='Wire value `workingDirectory`.')

class TraceRecorderValidateParamsRequestTargetVariant2(WireModel):
    """Typed DTO for the `trace_recorder_validate_params_request_target_variant_2` wire shape."""
    kind: str = Field(alias='kind', description='Wire value `kind`.')
    process_id: int = Field(alias='processId', description='Wire value `processId`.')

class TraceRecorderValidateResult(WireModel):
    """Typed DTO for the `trace_recorder_validate_result` wire shape."""
    output_trace: str = Field(alias='outputTrace', description='Wire value `outputTrace`.')
    valid: Literal[False, True] = Field(alias='valid', description='Wire value `valid`.')

class TraceTestSnapshotCreateAllParams(WireModel):
    """Typed DTO for the `trace_test_snapshot_create_all_params` wire shape."""
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    trace_path: str = Field(alias='tracePath', description='Wire value `tracePath`.')

class TraceTestSnapshotCreateParams(WireModel):
    """Typed DTO for the `trace_test_snapshot_create_params` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    limit: int | None = Field(default=None, alias='limit', description='Wire value `limit`.')
    schema_file: str | None = Field(default=None, alias='schemaFile', description="Direct-child JSON filename in the target's build/tests/snapshots/schemas folder; omission uses High P-code.")
    trace_path: str = Field(alias='tracePath', description='Wire value `tracePath`.')

class TraceTestSnapshotCreateResult(WireModel):
    """Typed DTO for the `trace_test_snapshot_create_result` wire shape."""
    elapsed_ms: int | None = Field(default=None, alias='elapsedMs', description='Wire value `elapsedMs`.')
    invocations_scanned: int = Field(alias='invocationsScanned', description='Wire value `invocationsScanned`.')
    invocations_unsupported: int = Field(alias='invocationsUnsupported', description='Wire value `invocationsUnsupported`.')
    snapshots_created: int = Field(alias='snapshotsCreated', description='Wire value `snapshotsCreated`.')
    target_failures: int = Field(alias='targetFailures', description='Wire value `targetFailures`.')
    targets: list[TraceTestSnapshotCreateResultTargetsItem] = Field(alias='targets', description='Wire value `targets`.')
    targets_created: int = Field(alias='targetsCreated', description='Wire value `targetsCreated`.')
    targets_processed: int = Field(alias='targetsProcessed', description='Wire value `targetsProcessed`.')
    targets_scanned: int = Field(alias='targetsScanned', description='Wire value `targetsScanned`.')
    targets_with_tests: int = Field(alias='targetsWithTests', description='Wire value `targetsWithTests`.')
    trace_file: str = Field(alias='traceFile', description='Wire value `traceFile`.')

class TraceTestSnapshotCreateResultTargetsItem(WireModel):
    """Typed DTO for the `trace_test_snapshot_create_result_targets_item` wire shape."""
    diagnostics: list[TraceTestSnapshotCreateResultTargetsItemDiagnosticsItem] = Field(alias='diagnostics', description='Wire value `diagnostics`.')
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    invocations_scanned: int = Field(alias='invocationsScanned', description='Wire value `invocationsScanned`.')
    module: str = Field(alias='module', description='Wire value `module`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    relative_entry: str = Field(alias='relativeEntry', description='Wire value `relativeEntry`.')
    snapshot_files: list[str] = Field(alias='snapshotFiles', description='Wire value `snapshotFiles`.')
    snapshots_created: int = Field(alias='snapshotsCreated', description='Wire value `snapshotsCreated`.')
    status: Literal['unsupported', 'failed', 'created', 'no_invocations'] = Field(alias='status', description='Wire value `status`.')

class TraceTestSnapshotCreateResultTargetsItemDiagnosticsItem(WireModel):
    """Typed DTO for the `trace_test_snapshot_create_result_targets_item_diagnostics_item` wire shape."""
    code: int = Field(alias='code', description='Wire value `code`.')
    message: str = Field(alias='message', description='Wire value `message`.')
    remediation: str = Field(alias='remediation', description='Wire value `remediation`.')

class TypeCreateParams(WireModel):
    """Typed DTO for the `type_create_params` wire shape."""
    alignment: int | None = Field(default=None, alias='alignment', description='Wire value `alignment`.')
    category: str | None = Field(default=None, alias='category', description='Wire value `category`.')
    comment: str | None = Field(default=None, alias='comment', description='Wire value `comment`.')
    declaration: str | None = Field(default=None, alias='declaration', description='Wire value `declaration`.')
    element_count: int | None = Field(default=None, alias='elementCount', description='Wire value `elementCount`.')
    element_type_id: str | None = Field(default=None, alias='elementTypeId', description='Wire value `elementTypeId`.')
    enum_values: list[TypeGetResultEnumValuesItem] | None = Field(default=None, alias='enumValues', description='Wire value `enumValues`.')
    fields: list[TypeGetResultFieldsItem] | None = Field(default=None, alias='fields', description='Wire value `fields`.')
    function_signature: TypeGetResultFunctionSignatureVariant2 | None = Field(default=None, alias='functionSignature', description='Wire value `functionSignature`.')
    kind: Literal['string', 'unknown', 'primitive', 'struct', 'enum', 'typedef', 'pointer', 'array', 'function-signature'] = Field(alias='kind', description='Wire value `kind`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    namespace_name: str | None = Field(default=None, alias='namespaceName', description='C++ namespace path, without a trailing separator.')
    path: str | None = Field(default=None, alias='path', description='Wire value `path`.')
    signed: Literal[False, True] | None = Field(default=None, alias='signed', description='Wire value `signed`.')
    size: int | None = Field(default=None, alias='size', description='Wire value `size`.')
    source_archive: str | None = Field(default=None, alias='sourceArchive', description='Wire value `sourceArchive`.')
    source_priority: int | None = Field(default=None, alias='sourcePriority', description='Wire value `sourcePriority`.')
    target_type_id: str | None = Field(default=None, alias='targetTypeId', description='Wire value `targetTypeId`.')
    type_id: str | None = Field(default=None, alias='typeId', description='Wire value `typeId`.')
    universal_id: str | None = Field(default=None, alias='universalId', description='Wire value `universalId`.')

class TypeCreateResult(WireModel):
    """Typed DTO for the `type_create_result` wire shape."""
    changed_files: list[str] = Field(alias='changedFiles', description='Wire value `changedFiles`.')
    entity_id: str = Field(alias='entityId', description='Wire value `entityId`.')
    impact: TypeCreateResultImpact | None = Field(default=None, alias='impact', description='Wire value `impact`.')
    invalidated_files: list[str] = Field(alias='invalidatedFiles', description='Wire value `invalidatedFiles`.')
    publication_pending: Literal[False, True] | None = Field(default=None, alias='publicationPending', description='True when the exact generated file invalidation is queued for background publication.')
    removed_files: list[str] = Field(alias='removedFiles', description='Wire value `removedFiles`.')
    revision: int = Field(alias='revision', description='Wire value `revision`.')
    source_file: TypesGetResultItemSourceFile | None = Field(default=None, alias='sourceFile', description='Wire value `sourceFile`.')
    source_version: int = Field(alias='sourceVersion', description='Wire value `sourceVersion`.')
    type: TypeGetResult | None = Field(default=None, alias='type', description='Wire value `type`.')

class TypeCreateResultImpact(WireModel):
    """Typed DTO for the `type_create_result_impact` wire shape."""
    affected_file_ids: list[str] = Field(alias='affectedFileIds', description='Wire value `affectedFileIds`.')
    affected_files: list[str] = Field(alias='affectedFiles', description='Wire value `affectedFiles`.')
    affected_function_ids: list[str] = Field(alias='affectedFunctionIds', description='Wire value `affectedFunctionIds`.')
    affected_type_ids: list[str] = Field(alias='affectedTypeIds', description='Wire value `affectedTypeIds`.')
    has_more_affected_functions: Literal[False, True] = Field(alias='hasMoreAffectedFunctions', description='Wire value `hasMoreAffectedFunctions`.')
    has_more_affected_types: Literal[False, True] = Field(alias='hasMoreAffectedTypes', description='Wire value `hasMoreAffectedTypes`.')
    limit: int = Field(alias='limit', description='Maximum dependent owners requested per type/function page; the current type is included separately.')
    next_function_cursor: None | str = Field(alias='nextFunctionCursor', description='Wire value `nextFunctionCursor`.')
    next_type_cursor: None | str = Field(alias='nextTypeCursor', description='Wire value `nextTypeCursor`.')
    references: list[TypeGetResultDependentsItem] = Field(alias='references', description='Wire value `references`.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')

class TypeDeleteParams(WireModel):
    """Typed DTO for the `type_delete_params` wire shape."""
    dependency_policy: Literal['reject', 'replace-with-undefined'] | None = Field(default=None, alias='dependencyPolicy', description='Wire value `dependencyPolicy`.')
    expected_revision: int | None = Field(default=None, alias='expectedRevision', description='Wire value `expectedRevision`.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')

class TypeGetParams(WireModel):
    """Typed DTO for the `type_get_params` wire shape."""
    revision: int | None = Field(default=None, alias='revision', description='Wire value `revision`.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')

class TypeGetResult(WireModel):
    """Typed DTO for the `type_get_result` wire shape."""
    alignment: int = Field(alias='alignment', description='Wire value `alignment`.')
    category: str = Field(alias='category', description='Wire value `category`.')
    comment: str | None = Field(default=None, alias='comment', description='Wire value `comment`.')
    computed_size: int | None = Field(default=None, alias='computedSize', description='Backend-computed occupied extent of members before any synthesized trailing padding.')
    declaration: str | None = Field(default=None, alias='declaration', description='Wire value `declaration`.')
    dependents: list[TypeGetResultDependentsItem] = Field(alias='dependents', description='Wire value `dependents`.')
    element_count: int | None = Field(default=None, alias='elementCount', description='Wire value `elementCount`.')
    element_type_id: None | str | None = Field(default=None, alias='elementTypeId', description='Wire value `elementTypeId`.')
    enum_values: list[TypeGetResultEnumValuesItem] = Field(alias='enumValues', description='Wire value `enumValues`.')
    fields: list[TypeGetResultFieldsItem] = Field(alias='fields', description='Wire value `fields`.')
    function_signature: None | TypeGetResultFunctionSignatureVariant2 | None = Field(default=None, alias='functionSignature', description='Wire value `functionSignature`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: Literal['string', 'unknown', 'primitive', 'struct', 'enum', 'typedef', 'pointer', 'array', 'function-signature'] = Field(alias='kind', description='Wire value `kind`.')
    last_modified: int | None = Field(default=None, alias='lastModified', description='Unix epoch milliseconds of the latest backend-recorded type change.')
    name: str = Field(alias='name', description='Wire value `name`.')
    namespace_name: str | None = Field(default=None, alias='namespaceName', description='C++ namespace path, without a trailing separator.')
    path: str = Field(alias='path', description='Wire value `path`.')
    revision: int = Field(alias='revision', description='Wire value `revision`.')
    signed: Literal[False, True] | None = Field(default=None, alias='signed', description='Wire value `signed`.')
    size: int = Field(alias='size', description='Wire value `size`.')
    source_archive: str | None = Field(default=None, alias='sourceArchive', description='Wire value `sourceArchive`.')
    source_file: None | TypesGetResultItemSourceFile = Field(alias='sourceFile', description='Wire value `sourceFile`.')
    source_priority: int | None = Field(default=None, alias='sourcePriority', description='Wire value `sourcePriority`.')
    target_type_id: None | str | None = Field(default=None, alias='targetTypeId', description='Wire value `targetTypeId`.')
    universal_id: str | None = Field(default=None, alias='universalId', description='Wire value `universalId`.')

class TypeGetResultDependentsItem(WireModel):
    """Typed DTO for the `type_get_result_dependents_item` wire shape."""
    data_id: str | None = Field(default=None, alias='dataId', description='Wire value `dataId`.')
    document_path: str | None = Field(default=None, alias='documentPath', description='Wire value `documentPath`.')
    entity_id: str = Field(alias='entityId', description='Wire value `entityId`.')
    entity_type: Literal['function', 'field', 'type', 'data'] = Field(alias='entityType', description='Wire value `entityType`.')
    field_id: str | None = Field(default=None, alias='fieldId', description='Wire value `fieldId`.')
    function_id: str | None = Field(default=None, alias='functionId', description='Wire value `functionId`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    range: SourceMapResultEntriesItemRange | None = Field(default=None, alias='range', description='Wire value `range`.')
    type_id: str | None = Field(default=None, alias='typeId', description='Wire value `typeId`.')

class TypeGetResultEnumValuesItem(WireModel):
    """Typed DTO for the `type_get_result_enum_values_item` wire shape."""
    comment: str | None = Field(default=None, alias='comment', description='Wire value `comment`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    ordinal: int = Field(alias='ordinal', description='Wire value `ordinal`.')
    value: str = Field(alias='value', description='Wire value `value`.')

class TypeGetResultFieldsItem(WireModel):
    """Typed DTO for the `type_get_result_fields_item` wire shape."""
    bit_offset: int | None = Field(default=None, alias='bitOffset', description='Least-significant-bit offset within the allocated storage, when `bitSize` is positive.')
    bit_size: int | None = Field(default=None, alias='bitSize', description='Width in bits; zero or omitted means this is a regular structure member.')
    comment: str | None = Field(default=None, alias='comment', description='Wire value `comment`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    length: int = Field(alias='length', description='Canonical byte length derived by the backend from typeId; never independently editable.')
    name: str = Field(alias='name', description='Wire value `name`.')
    offset: int = Field(alias='offset', description='Wire value `offset`.')
    ordinal: int | None = Field(default=None, alias='ordinal', description='Wire value `ordinal`.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')
    type_name: str = Field(alias='typeName', description='Wire value `typeName`.')

class TypeGetResultFunctionSignatureVariant2(WireModel):
    """Typed DTO for the `type_get_result_function_signature_variant_2` wire shape."""
    calling_convention: str = Field(alias='callingConvention', description='Wire value `callingConvention`.')
    comment: str | None = Field(default=None, alias='comment', description='User documentation for the function/prototype represented by this signature.')
    inline: Literal[False, True] = Field(alias='inline', description='Wire value `inline`.')
    no_return: Literal[False, True] = Field(alias='noReturn', description='Wire value `noReturn`.')
    parameters: list[FunctionGetResultPrototypeParametersItem] = Field(alias='parameters', description='Wire value `parameters`.')
    return_storage: FunctionGetResultPrototypeParametersItemStorage | None = Field(default=None, alias='returnStorage', description='Wire value `returnStorage`.')
    return_type_id: str = Field(alias='returnTypeId', description='Wire value `returnTypeId`.')
    return_type_name: str = Field(alias='returnTypeName', description='Wire value `returnTypeName`.')
    this_call: Literal[False, True] | None = Field(default=None, alias='thisCall', description='Wire value `thisCall`.')
    varargs: Literal[False, True] = Field(alias='varargs', description='Wire value `varargs`.')

class TypeImpactParams(WireModel):
    """Typed DTO for the `type_impact_params` wire shape."""
    change: TypeUpdateParams | None = Field(default=None, alias='change', description='Wire value `change`.')
    expected_revision: int | None = Field(default=None, alias='expectedRevision', description='Wire value `expectedRevision`.')
    function_cursor: str | None = Field(default=None, alias='functionCursor', description='Exclusive cursor from `nextFunctionCursor`.')
    limit: int | None = Field(default=None, alias='limit', description='Maximum dependent identities returned per owner kind; defaults to 200, maximum 1,000.')
    type_cursor: str | None = Field(default=None, alias='typeCursor', description='Exclusive cursor from `nextTypeCursor`.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')

class TypeUpdateParams(WireModel):
    """Typed DTO for the `type_update_params` wire shape."""
    alignment: int | None = Field(default=None, alias='alignment', description='Wire value `alignment`.')
    category: str | None = Field(default=None, alias='category', description='Wire value `category`.')
    comment: str | None = Field(default=None, alias='comment', description='Wire value `comment`.')
    declaration: str | None = Field(default=None, alias='declaration', description='Wire value `declaration`.')
    element_count: int | None = Field(default=None, alias='elementCount', description='Wire value `elementCount`.')
    element_type_id: str | None = Field(default=None, alias='elementTypeId', description='Wire value `elementTypeId`.')
    enum_values: list[TypeGetResultEnumValuesItem] | None = Field(default=None, alias='enumValues', description='Wire value `enumValues`.')
    expected_revision: int | None = Field(default=None, alias='expectedRevision', description='Wire value `expectedRevision`.')
    fields: list[TypeGetResultFieldsItem] | None = Field(default=None, alias='fields', description='Wire value `fields`.')
    function_signature: TypeGetResultFunctionSignatureVariant2 | None = Field(default=None, alias='functionSignature', description='Wire value `functionSignature`.')
    kind: Literal['string', 'unknown', 'primitive', 'struct', 'enum', 'typedef', 'pointer', 'array', 'function-signature'] | None = Field(default=None, alias='kind', description='Wire value `kind`.')
    name: str | None = Field(default=None, alias='name', description='Wire value `name`.')
    namespace_name: str | None = Field(default=None, alias='namespaceName', description='C++ namespace path, without a trailing separator.')
    path: str | None = Field(default=None, alias='path', description='Wire value `path`.')
    signed: Literal[False, True] | None = Field(default=None, alias='signed', description='Wire value `signed`.')
    size: int | None = Field(default=None, alias='size', description='Wire value `size`.')
    source_archive: str | None = Field(default=None, alias='sourceArchive', description='Wire value `sourceArchive`.')
    source_priority: int | None = Field(default=None, alias='sourcePriority', description='Wire value `sourcePriority`.')
    target_type_id: str | None = Field(default=None, alias='targetTypeId', description='Wire value `targetTypeId`.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')
    universal_id: str | None = Field(default=None, alias='universalId', description='Wire value `universalId`.')

class TypesGetParams(WireModel):
    """Typed DTO for the `types_get_params` wire shape."""
    limit: int | None = Field(default=None, alias='limit', description='Number of summaries to return, from one through the server maximum of 64. Defaults to 64.')
    offset: int | None = Field(default=None, alias='offset', description='Zero-based offset into the current type ID order. Defaults to zero.')
    type_ids: list[str] | None = Field(default=None, alias='typeIds', description='Exact stable type identities to read in one indexed batch; at most 128, and cannot be combined with paging.')

class TypesGetResultItem(WireModel):
    """Typed DTO for the `types_get_result_item` wire shape."""
    alignment: int | None = Field(default=None, alias='alignment', description='Wire value `alignment`.')
    comment: str | None = Field(default=None, alias='comment', description='Wire value `comment`.')
    element_count: int | None = Field(default=None, alias='elementCount', description='Positive array extent when this summary describes an array.')
    element_type_id: str | None = Field(default=None, alias='elementTypeId', description='Canonical element type for arrays and nested derived types.')
    enum_value_count: int | None = Field(default=None, alias='enumValueCount', description='Wire value `enumValueCount`.')
    field_count: int | None = Field(default=None, alias='fieldCount', description='Wire value `fieldCount`.')
    fields: list[TypesGetResultItemFieldsItem] = Field(alias='fields', description='Wire value `fields`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    kind: Literal['string', 'unknown', 'primitive', 'struct', 'enum', 'typedef', 'pointer', 'array', 'function-signature'] = Field(alias='kind', description='Wire value `kind`.')
    last_modified: int | None = Field(default=None, alias='lastModified', description='Unix epoch milliseconds of the latest backend-recorded type change.')
    name: str = Field(alias='name', description='Wire value `name`.')
    namespace_name: str | None = Field(default=None, alias='namespaceName', description='C++ namespace path, without a trailing separator.')
    parameter_count: int | None = Field(default=None, alias='parameterCount', description='Wire value `parameterCount`.')
    path: str | None = Field(default=None, alias='path', description='Wire value `path`.')
    revision: int | None = Field(default=None, alias='revision', description='Wire value `revision`.')
    size: int | None = Field(default=None, alias='size', description='Wire value `size`.')
    source_file: TypesGetResultItemSourceFile | None = Field(default=None, alias='sourceFile', description='Wire value `sourceFile`.')
    target_type_id: str | None = Field(default=None, alias='targetTypeId', description='Canonical target type for pointers and typedefs.')

class TypesGetResultItemFieldsItem(WireModel):
    """Typed DTO for the `types_get_result_item_fields_item` wire shape."""
    id: str = Field(alias='id', description='Wire value `id`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    offset: int = Field(alias='offset', description='Wire value `offset`.')
    type_id: str = Field(alias='typeId', description='Wire value `typeId`.')

class TypesGetResultItemSourceFile(WireModel):
    """Typed DTO for the `types_get_result_item_source_file` wire shape."""
    file_id: str = Field(alias='fileId', description='Wire value `fileId`.')
    relative_path: str = Field(alias='relativePath', description='Wire value `relativePath`.')

class TypesReportsGenerateParams(WireModel):
    """Typed DTO for the `types_reports_generate_params` wire shape."""
    limit: int | None = Field(default=None, alias='limit', description='Number of descriptors to inspect, from one through 64. Defaults to 64.')
    offset: int | None = Field(default=None, alias='offset', description='Zero-based offset in stable type-ID order. Defaults to zero.')

class TypesReportsGenerateResult(WireModel):
    """Typed DTO for the `types_reports_generate_result` wire shape."""
    generated_type_count: int = Field(alias='generatedTypeCount', description='Number of reportable descriptors in this page.')
    has_more: Literal[False, True] = Field(alias='hasMore', description='Whether another descriptor page remains.')
    limit: int = Field(alias='limit', description='Maximum descriptor count requested for this page.')
    next_offset: int = Field(alias='nextOffset', description='Offset to request for the next page.')
    offset: int = Field(alias='offset', description='Offset requested for this page.')
    reports: list[TypesReportsGenerateResultReportsItem] = Field(alias='reports', description='Reportable structures, unions, enums, and other standalone type documents in this page.')
    total_type_count: int = Field(alias='totalTypeCount', description='Exact current descriptor count from the indexed projection.')

class TypesReportsGenerateResultReportsItem(WireModel):
    """Typed DTO for the `types_reports_generate_result_reports_item` wire shape."""
    filename: str = Field(alias='filename', description='Sanitized lowercase filename derived from the display name.')
    kind: Literal['string', 'unknown', 'primitive', 'struct', 'enum', 'typedef', 'pointer', 'array', 'function-signature'] = Field(alias='kind', description='Current canonical wire kind of the descriptor.')
    markdown: str = Field(alias='markdown', description='Complete generated Markdown for this type.')
    name: str = Field(alias='name', description='Backend-normalized display name used by generated links.')
    type_id: str = Field(alias='typeId', description='Stable identity of the descriptor described by this report.')

class WorkspaceInitializeParams(WireModel):
    """Typed DTO for the `workspace_initialize_params` wire shape."""
    project: WorkspaceInitializeParamsProject | None = Field(default=None, alias='project', description='Wire value `project`.')
    root_path: str = Field(alias='rootPath', description='Wire value `rootPath`.')

class WorkspaceInitializeParamsProject(WireModel):
    """Typed DTO for the `workspace_initialize_params_project` wire shape."""
    analysis_complete: Literal[False, True] | None = Field(default=None, alias='analysisComplete', description='Wire value `analysisComplete`.')
    architecture: str = Field(alias='architecture', description='Wire value `architecture`.')
    binary_path: str = Field(alias='binaryPath', description='Wire value `binaryPath`.')
    compiler: str = Field(alias='compiler', description='Wire value `compiler`.')
    fixture_profile: Literal['test-analyzers-integration'] | None = Field(default=None, alias='fixtureProfile', description='Explicit opt-in to deterministic data for ready-mode and RPC integration fixtures.')
    id: str = Field(alias='id', description='Wire value `id`.')
    migration_format: str | None = Field(default=None, alias='migrationFormat', description='Stable provider identity recorded for projects created by a migrator.')
    migration_source_path: str | None = Field(default=None, alias='migrationSourcePath', description='Original selected source path kept for project provenance.')
    name: str = Field(alias='name', description='Wire value `name`.')
    root_path: str = Field(alias='rootPath', description='Wire value `rootPath`.')

class WorkspaceInitializeResult(WireModel):
    """Typed DTO for the `workspace_initialize_result` wire shape."""
    files: list[WorkspaceInitializeResultFilesItem] = Field(alias='files', description='Wire value `files`.')
    generation: WorkspaceInitializeResultGeneration | None = Field(default=None, alias='generation', description='Wire value `generation`.')
    generation_pending: Literal[False, True] | None = Field(default=None, alias='generationPending', description='Non-blocking function-generation progress for project-open source trees.')
    root_path: str = Field(alias='rootPath', description='Wire value `rootPath`.')
    root_relative_path: str = Field(alias='rootRelativePath', description='Wire value `rootRelativePath`.')
    source_version: int = Field(alias='sourceVersion', description='Wire value `sourceVersion`.')

class WorkspaceInitializeResultFilesItem(WireModel):
    """Typed DTO for the `workspace_initialize_result_files_item` wire shape."""
    absolute_path: str = Field(alias='absolutePath', description='Wire value `absolutePath`.')
    file_id: str = Field(alias='fileId', description='Wire value `fileId`.')
    kind: Literal['header', 'implementation'] = Field(alias='kind', description='Wire value `kind`.')
    language: str = Field(alias='language', description='Wire value `language`.')
    materialized: Literal[False, True] | None = Field(default=None, alias='materialized', description='False while a background source-generation job has not written this file yet.')
    members: list[WorkspaceInitializeResultFilesItemMembersItem] = Field(alias='members', description='All typed entity roles owned by this physical file.')
    relative_path: str = Field(alias='relativePath', description='Wire value `relativePath`.')

class WorkspaceInitializeResultFilesItemMembersItem(WireModel):
    """Typed DTO for the `workspace_initialize_result_files_item_members_item` wire shape."""
    display_name: str | None = Field(default=None, alias='displayName', description='Readable type/global source name; absent names fall back to entityId.')
    entity_id: str = Field(alias='entityId', description='Wire value `entityId`.')
    entity_kind: Literal['function', 'type', 'global'] = Field(alias='entityKind', description='Wire value `entityKind`.')
    has_source_declaration: Literal[False, True] | None = Field(default=None, alias='hasSourceDeclaration', description='False when the C++ renderer keeps only an identity/comment marker for this descriptor.')
    ordinal: int = Field(alias='ordinal', description='Wire value `ordinal`.')
    role: Literal['declaration', 'definition'] = Field(alias='role', description='Wire value `role`.')

class WorkspaceInitializeResultGeneration(WireModel):
    """Typed DTO for the `workspace_initialize_result_generation` wire shape."""
    completed_functions: int = Field(alias='completedFunctions', description='Function generation attempts settled by the current pass; failures are listed below.')
    errors: list[WorkspaceInitializeResultGenerationErrorsItem] = Field(alias='errors', description='Per-function native decompilation or source-generation failures.')
    state: Literal['partial', 'complete', 'queued', 'running', 'idle'] = Field(alias='state', description='Current queue state; partial means all eligible work finished with at least one per-function failure.')
    total_functions: int = Field(alias='totalFunctions', description='Function artifacts scheduled by the current generation pass.')

class WorkspaceInitializeResultGenerationErrorsItem(WireModel):
    """Typed DTO for the `workspace_initialize_result_generation_errors_item` wire shape."""
    function_id: str = Field(alias='functionId', description='Wire value `functionId`.')
    message: str = Field(alias='message', description='Wire value `message`.')

class WorkspaceLoadParams(WireModel):
    """Typed DTO for the `workspace_load_params` wire shape."""
    function_limit: int | None = Field(default=None, alias='functionLimit', description='Number of function summaries to return; defaults to 512 and is capped at 4,096.')
    function_offset: int | None = Field(default=None, alias='functionOffset', description='Zero-based offset in the stable function catalog; defaults to zero.')

class WorkspaceLoadResult(WireModel):
    """Typed DTO for the `workspace_load_result` wire shape."""
    backend_build_timestamp: str | None = Field(default=None, alias='backendBuildTimestamp', description='UTC timestamp emitted by production builds; mock backends may omit it.')
    backend_version: str = Field(alias='backendVersion', description='Wire value `backendVersion`.')
    function_count: int | None = Field(default=None, alias='functionCount', description='Total number of functions, including summaries outside this response page.')
    function_offset: int | None = Field(default=None, alias='functionOffset', description='Zero-based offset represented by functions; defaults to zero on legacy backends.')
    functions: list[WorkspaceLoadResultFunctionsItem] = Field(alias='functions', description='Bounded function-summary page; use functionOffset/functionLimit to page a large catalog.')
    functions_complete: Literal[False, True] | None = Field(default=None, alias='functionsComplete', description='True only when functions contains the full project catalog.')
    generated_source: WorkspaceInitializeResult | None = Field(default=None, alias='generatedSource', description='Wire value `generatedSource`.')
    image: WorkspaceLoadResultImage = Field(alias='image', description='Wire value `image`.')
    initial_function: None | WorkspaceLoadResultFunctionsItem | None = Field(default=None, alias='initialFunction', description='First body-backed function summary for opening code without downloading the entire function catalog.')
    project: WorkspaceLoadResultProject | None = Field(default=None, alias='project', description='Wire value `project`.')

class WorkspaceLoadResultFunctionsItem(WireModel):
    """Typed DTO for the `workspace_load_result_functions_item` wire shape."""
    block_count: int = Field(alias='blockCount', description='Wire value `blockCount`.')
    calling_convention: str = Field(alias='callingConvention', description='Wire value `callingConvention`.')
    end: str = Field(alias='end', description='Wire value `end`.')
    entry: str = Field(alias='entry', description='Wire value `entry`.')
    id: str = Field(alias='id', description='Wire value `id`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    listing_state_stale: Literal[False, True] | None = Field(default=None, alias='listingStateStale', description='True when an instruction overlay invalidated graph and membership data pending reanalysis.')
    name: str = Field(alias='name', description='Wire value `name`.')
    parameter_count: int = Field(alias='parameterCount', description='Wire value `parameterCount`.')

class WorkspaceLoadResultImage(WireModel):
    """Typed DTO for the `workspace_load_result_image` wire shape."""
    architecture: str = Field(alias='architecture', description='Wire value `architecture`.')
    image_base: str = Field(alias='imageBase', description='Wire value `imageBase`.')
    image_end: str = Field(alias='imageEnd', description='Wire value `imageEnd`.')
    image_id: str = Field(alias='imageId', description='Wire value `imageId`.')
    name: str = Field(alias='name', description='Wire value `name`.')
    preferred_image_base: str | None = Field(default=None, alias='preferredImageBase', description='Preferred PE base used to translate loaded runtime addresses back to image VAs.')

class WorkspaceLoadResultProject(WireModel):
    """Typed DTO for the `workspace_load_result_project` wire shape."""
    analysis_status: Literal['not-analyzed', 'ready'] = Field(alias='analysisStatus', description='Wire value `analysisStatus`.')
    project: WorkspaceInitializeParamsProject | None = Field(default=None, alias='project', description='Wire value `project`.')
    state: Literal['closed', 'open'] = Field(alias='state', description='Wire value `state`.')

__all__ = [
    'AnalysisCatalogResultItem',
    'AnalysisCatalogResultItemSettingsItem',
    'AnalysisStartParams',
    'AnalysisStartParamsSettings',
    'AnalysisStartParamsSettingsAdditionalValue',
    'AnalysisStartResult',
    'AnalysisStartResultEventsItem',
    'CfgGetParams',
    'CfgGetResult',
    'CfgGetResultBlocksItem',
    'CfgGetResultEdgesItem',
    'DebugAttachParams',
    'DebugCapabilitiesParams',
    'DebugCapabilitiesResult',
    'DebugLaunchParams',
    'DebugLaunchParamsEnvironment',
    'DebugLaunchResult',
    'DebugLaunchResultRuntimeLibrary',
    'DebugPcodeSnapshotLaunchParams',
    'DebugProcessesResultItem',
    'DebugSessionBreakpointEnableParams',
    'DebugSessionBreakpointEnableResult',
    'DebugSessionBreakpointRemoveParams',
    'DebugSessionBreakpointRemoveResult',
    'DebugSessionBreakpointsParams',
    'DebugSessionBreakpointsResultItem',
    'DebugSessionBreakpointsSetParamsVariant2BreakpointsItem',
    'DebugSessionBreakpointsSetResultItem',
    'DebugSessionCloseParams',
    'DebugSessionCloseResult',
    'DebugSessionContinueParams',
    'DebugSessionEventsParams',
    'DebugSessionEventsResultItemVariant2',
    'DebugSessionFrameEvaluateParams',
    'DebugSessionFrameVariablesParams',
    'DebugSessionFrameVariablesResultItem',
    'DebugSessionLibraryLoadParams',
    'DebugSessionMemoryReadParams',
    'DebugSessionMemoryReadResult',
    'DebugSessionMemoryRegionsParams',
    'DebugSessionMemoryRegionsResultItem',
    'DebugSessionMemoryWriteParams',
    'DebugSessionModulesParams',
    'DebugSessionModulesResultItem',
    'DebugSessionPauseParams',
    'DebugSessionRegistersResultItem',
    'DebugSessionSourceResolveParams',
    'DebugSessionSourceResolveResultItem',
    'DebugSessionStackTraceResultItem',
    'DebugSessionStackTraceResultItemNativeSource',
    'DebugSessionStateParams',
    'DebugSessionStateResult',
    'DebugSessionStepLineParams',
    'DebugSessionStepLineResult',
    'DebugSessionStepParams',
    'DebugSessionStepResultVariant2',
    'DebugSessionSymbolResolveParams',
    'DebugSessionSymbolResolveResult',
    'DebugSessionThreadSelectParams',
    'DebugSessionThreadSelectResult',
    'DebugSessionThreadsParams',
    'DebugSessionThreadsResultItem',
    'DebugSessionTraceContinueParams',
    'DebugSessionTraceInfoParams',
    'DebugSessionTracePositionParams',
    'DebugSessionTraceSeekParams',
    'DebugSessionTraceStepParams',
    'DebugSessionTraceWatchpointParams',
    'DebugSessionWatchpointAddParams',
    'DebugSessionWatchpointEnableParams',
    'DebugSessionWatchpointEnableResult',
    'DebugSessionWatchpointRemoveParams',
    'DebugSessionWatchpointRemoveResult',
    'DebugSessionWatchpointsParams',
    'DebugSessionWatchpointsResultItem',
    'DebugSessionsResultItem',
    'DebugTraceOpenParams',
    'DebugTraceOpenResult',
    'DebugTraceOpenResultTrace',
    'DebugTraceOpenResultTraceFirstPosition',
    'DecompilerGetParams',
    'DecompilerGetResult',
    'EventsFacetsResult',
    'EventsGetParams',
    'EventsGetResultVariant2',
    'EventsGetResultVariant2FieldsItem',
    'EventsListParams',
    'EventsListResult',
    'EventsListResultItemsItem',
    'FunctionDependenciesParams',
    'FunctionDependentsParams',
    'FunctionDependentsResult',
    'FunctionDependentsResultFunctionDetails',
    'FunctionDependentsResultFunctionDetailsAdditionalValue',
    'FunctionGetParams',
    'FunctionGetResult',
    'FunctionGetResultLocalsItem',
    'FunctionGetResultParametersItem',
    'FunctionGetResultPrototype',
    'FunctionGetResultPrototypeParametersItem',
    'FunctionGetResultPrototypeParametersItemStorage',
    'FunctionGetResultSourceFiles',
    'FunctionPrototypeSearchParams',
    'FunctionPrototypeSearchResult',
    'FunctionPrototypeSearchResultResultsItem',
    'FunctionPrototypeSetParams',
    'FunctionPrototypeSetResult',
    'FunctionReportsGenerateParams',
    'FunctionReportsGenerateParamsCursor',
    'FunctionReportsGenerateResult2',
    'FunctionReportsGenerateResult2NextCursorVariant2',
    'FunctionReportsGenerateResult2ReportsItem',
    'FunctionResolveAddressParams',
    'GlobalGetParams',
    'GlobalGetResult',
    'HighPcodeGetParams',
    'HighPcodeGetResult',
    'HighPcodeGetResultHighControlFlowBlocksItem',
    'HighPcodeGetResultHighControlFlowEdgesItem',
    'HighPcodeGetResultInstructionsItem',
    'HighPcodeGetResultLocalVariablesItem',
    'HighPcodeGetResultLocalVariablesItemStorageItem',
    'HighPcodeGetResultOperationsItem',
    'HighPcodeGetResultOperationsItemInputProvenanceItem',
    'HighPcodeGetResultOperationsItemPhiInputsItem',
    'HighPcodeGetResultOperationsItemProvenance',
    'HighPcodeGetResultValuesItem',
    'InstructionDeleteParams',
    'InstructionDeleteResult',
    'InstructionOverrideParams',
    'InstructionOverrideResult',
    'InstructionsGetParams',
    'InstructionsGetResult',
    'InstructionsGetResultInstructionsItem',
    'InstructionsGetResultInstructionsItemPcodeItem',
    'InstructionsGetResultInstructionsItemPcodeItemRegistersItem',
    'InstructionsGetResultInstructionsItemPcodeItemVarnodesItem',
    'ListingBookmarkCreateParams',
    'ListingBookmarkDeleteParams',
    'ListingBookmarkDeleteResult',
    'ListingBookmarkGetParams',
    'ListingBookmarkUpdateParams',
    'ListingBookmarksParams',
    'ListingBookmarksParamsCursor',
    'ListingBookmarksResult',
    'ListingBreakpointSetParams',
    'ListingDataSetTypeParams',
    'ListingEdgesParams',
    'ListingEdgesResult',
    'ListingEdgesResultEdgesItem',
    'ListingInfoParams',
    'ListingInfoResult',
    'ListingInfoResultSegmentsItem',
    'ListingInfoResultSettings',
    'ListingInfoResultSettingsColumnWidths',
    'ListingRangeParams',
    'ListingRangeResult',
    'ListingRangeResultEntriesItemVariant1',
    'ListingRangeResultEntriesItemVariant1Bookmark',
    'ListingRangeResultEntriesItemVariant1Breakpoint',
    'ListingRangeResultEntriesItemVariant1Function',
    'ListingRangeResultEntriesItemVariant1FunctionLocalsItem',
    'ListingRangeResultEntriesItemVariant1FunctionParametersItem',
    'ListingRangeResultEntriesItemVariant1FunctionXrefsItem',
    'ListingRangeResultEntriesItemVariant2',
    'ListingRangeResultEntriesItemVariant3',
    'ListingRangeResultEntriesItemVariant4',
    'ListingRangeResultEntriesItemVariant4ChildrenItem',
    'ListingRangeResultEntriesItemVariant5',
    'ListingResolvePositionParams',
    'ListingResolvePositionResult',
    'ListingResolvePositionsParams',
    'ListingResolvePositionsResult',
    'ListingResolvePositionsResultPositionsItem',
    'ListingXrefsParams',
    'ListingXrefsResult',
    'NotificationsNextParams',
    'NotificationsNextResult',
    'NotificationsNextResultEventsItemVariant1',
    'NotificationsNextResultEventsItemVariant1Params',
    'NotificationsNextResultEventsItemVariant2',
    'NotificationsNextResultEventsItemVariant2Params',
    'NotificationsNextResultEventsItemVariant3',
    'NotificationsNextResultEventsItemVariant3ParamsVariant1',
    'NotificationsNextResultEventsItemVariant3ParamsVariant1StopReason',
    'NotificationsNextResultEventsItemVariant3ParamsVariant1StopReasonException',
    'NotificationsNextResultEventsItemVariant3ParamsVariant2',
    'NotificationsNextResultEventsItemVariant3ParamsVariant3',
    'NotificationsNextResultEventsItemVariant3ParamsVariant3Event',
    'NotificationsNextResultEventsItemVariant4',
    'NotificationsNextResultEventsItemVariant4Params',
    'NotificationsNextResultEventsItemVariant4ParamsAnalyzersItem',
    'NotificationsNextResultEventsItemVariant4ParamsAnalyzersItemEntityDelta',
    'NotificationsNextResultEventsItemVariant5',
    'NotificationsNextResultEventsItemVariant5Params',
    'NotificationsNextResultEventsItemVariant5ParamsEntitiesItem',
    'PcodeSnapshotTestParams',
    'PcodeSnapshotTestResult2',
    'ProgramAnalysisBuildParams',
    'ProgramAnalysisBuildResult',
    'ProgramAnalysisDfgFunctionForIdParams',
    'ProgramAnalysisDfgFunctionForIdResult',
    'ProgramAnalysisDfgFunctionPageParams',
    'ProgramAnalysisDfgFunctionPageResult',
    'ProgramAnalysisDfgFunctionPageResultRowsItemVariant1',
    'ProgramAnalysisDfgFunctionPageResultRowsItemVariant2',
    'ProgramAnalysisDfgFunctionPageResultRowsItemVariant3',
    'ProgramAnalysisDfgFunctionPageResultRowsItemVariant4',
    'ProgramAnalysisDfgFunctionPageResultRowsItemVariant4RegisterCompositionVariant2',
    'ProgramAnalysisDfgFunctionPageResultRowsItemVariant4StorageVariant2',
    'ProgramAnalysisDfgFunctionPageResultRowsItemVariant4UsesItem',
    'ProgramAnalysisDfgFunctionPageResultRowsItemVariant5',
    'ProgramAnalysisDfgFunctionPageResultRowsItemVariant6',
    'ProgramAnalysisDfgFunctionSummaryParams',
    'ProgramAnalysisDfgFunctionSummaryResult',
    'ProgramAnalysisDfgFunctionSummaryResultCounts',
    'ProgramAnalysisDfgFunctionsParams',
    'ProgramAnalysisDfgFunctionsParamsReaderPinVariant2',
    'ProgramAnalysisDfgFunctionsResult',
    'ProgramAnalysisDfgFunctionsResultFunctionsItem',
    'ProgramAnalysisDfgValueFlowPageParams',
    'ProgramAnalysisDfgValueFlowPageParamsCursor',
    'ProgramAnalysisDfgValueFlowPageParamsRangesItem',
    'ProgramAnalysisDfgValueFlowPageResult',
    'ProgramAnalysisDfgValueFlowPageResultFrontiersItem',
    'ProgramAnalysisDfgValueFlowPageResultNodesItem',
    'ProgramAnalysisDfgValueFlowPageResultNodesItemGlobalMemoryVariant2',
    'ProgramAnalysisDfgValueFlowPageResultTransitionsItem',
    'ProgramAnalysisDfgValueFlowReleaseCursorParams',
    'ProgramAnalysisDfgValueFlowReleaseCursorResult',
    'ProgramAnalysisStatusResult',
    'ProgramAnalysisStatusResultAttempt',
    'ProgramAnalysisStatusResultPublished',
    'ProgramAnalysisStatusResultPublishedBundleVariant2',
    'ProgramAnalysisStatusResultPublishedGlobalDfgVariant2',
    'ProgramAnalysisStatusResultPublishedGlobalDfgVariant2Coverage',
    'ProgramAnalysisStatusResultPublishedProgramSemanticModelVariant2',
    'ProgramSemanticsContextParams',
    'ProgramSemanticsContextResult',
    'ProgramSemanticsContextResultContextVariant2',
    'ProgramSemanticsContextResultContextVariant2GuardAlternativesItem',
    'ProgramSemanticsContextResultContextVariant2SubjectVariant2',
    'ProgramSemanticsContextResultContextVariant2TypedPredicatesItem',
    'ProgramSemanticsDispatchParams',
    'ProgramSemanticsDispatchResult',
    'ProgramSemanticsDispatchResultDispatchesItem',
    'ProgramSemanticsDispatchResultDispatchesItemFact',
    'ProgramSemanticsDispatchResultDispatchesItemFactCandidateFunctionsItem',
    'ProgramSemanticsDispatchResultDispatchesItemFactCandidateFunctionsItemEntry',
    'ProgramSemanticsDispatchResultDispatchesItemFactImageReadsItem',
    'ProgramSemanticsDispatchResultDispatchesItemFactValueFlowItem',
    'ProgramSemanticsExplainParams',
    'ProgramSemanticsExplainResult',
    'ProgramSemanticsExplainResultProofItemsItemParentVariant1',
    'ProgramSemanticsExplainResultProofItemsItemParentVariant2',
    'ProgramSemanticsExplainResultRelationVariant2',
    'ProgramSemanticsFieldEvidenceParams',
    'ProgramSemanticsFieldEvidenceParamsCursorVariant2',
    'ProgramSemanticsFieldEvidenceResult',
    'ProgramSemanticsFieldEvidenceResultFieldsItem',
    'ProgramSemanticsFrontiersParams',
    'ProgramSemanticsFrontiersResult',
    'ProgramSemanticsFrontiersResultFrontiersItem',
    'ProgramSemanticsFrontiersResultFrontiersItemBitRangeVariant2',
    'ProgramSemanticsFunctionGroupsParams',
    'ProgramSemanticsFunctionGroupsResult',
    'ProgramSemanticsFunctionGroupsResultGroupsItem',
    'ProgramSemanticsGroupFieldsParams',
    'ProgramSemanticsGroupFieldsResult',
    'ProgramSemanticsGroupFieldsResultFieldsItem',
    'ProgramSemanticsGroupFieldsResultFieldsItemAddressTermsItem',
    'ProgramSemanticsGroupFieldsResultFieldsItemBitMappingsItem',
    'ProgramSemanticsGroupFieldsResultFieldsItemLogicalBitsVariant2',
    'ProgramSemanticsGroupFieldsResultFieldsItemOperationReference',
    'ProgramSemanticsGroupParams',
    'ProgramSemanticsGroupRelationsParams',
    'ProgramSemanticsGroupRelationsResult',
    'ProgramSemanticsGroupResult',
    'ProgramSemanticsGroupResultContributorsItem',
    'ProgramSemanticsGroupResultGroup',
    'ProgramSemanticsNodeViewsParams',
    'ProgramSemanticsNodeViewsResult',
    'ProgramSemanticsProofsParams',
    'ProgramSemanticsProofsResult',
    'ProgramSemanticsProofsResultProofsItem',
    'ProgramSemanticsProofsResultProofsItemItemVariant1',
    'ProgramSemanticsProofsResultProofsItemItemVariant2',
    'ProgramSemanticsProofsResultProofsItemItemVariant3',
    'ProgramSemanticsRelationsParams',
    'ProgramSemanticsRelationsParamsAfterCursorVariant2',
    'ProgramSemanticsRelationsResult',
    'ProgramSemanticsRelationsResultNextCursorVariant2',
    'ProgramSemanticsRelationsResultRelationsItem',
    'ProgramSemanticsRelationsResultRelationsItemDestinationBitsVariant2',
    'ProgramSemanticsRelationsResultRelationsItemSourceBitsVariant2',
    'ProgramSemanticsTagsParams',
    'ProgramSemanticsTagsResult',
    'ProgramSemanticsTagsResultAssignmentsItem',
    'ProjectCreateParams',
    'ProjectMigrateParams',
    'ProjectMigrateResult',
    'ProjectMigrateResultManifest',
    'ProjectMigrateResultManifestEntityCounts',
    'ProjectMigrateResultManifestMetadata',
    'ProjectMigrateResultStorage',
    'ProjectMigrationFormatsResult2',
    'ProjectMigrationFormatsResult2FormatsItem',
    'RuntimePatchCreateTestsParams',
    'RuntimePatchCreateTestsResult2',
    'RuntimePatchEditFunctionParams',
    'RuntimePatchEditFunctionResult2',
    'SearchDeleteParams',
    'SearchDeleteResult',
    'SearchGlobalParams',
    'SearchGlobalParamsCursor',
    'SearchGlobalResult',
    'SearchGlobalResultResultsItem',
    'SearchGlobalResultResultsItemNavigationVariant1',
    'SearchGlobalResultResultsItemNavigationVariant2',
    'SearchGlobalResultResultsItemNavigationVariant3',
    'SourceCollectStructureMethodsParams',
    'SourceDependentsParams',
    'SourceDependentsParamsAfterSourceFile',
    'SourceDependentsResult',
    'SourceDependentsResultSourceFilesItem',
    'SourceEntityLocationSetParams',
    'SourceFileGetParams',
    'SourceFileGetResult',
    'SourceFileLayoutSetParams',
    'SourceFileLayoutSetParamsMemberOrderItem',
    'SourceFileSearchParams',
    'SourceFileSearchResult',
    'SourceFileSearchResultFilesItem',
    'SourceMapParams',
    'SourceMapResult',
    'SourceMapResultEntriesItem',
    'SourceMapResultEntriesItemRange',
    'SourceMapResultHighPcodeSourceNodesItem',
    'SourceMapResultInstructionCoverageMappingsItem',
    'SourceMapResultInstructionMappingsItem',
    'SourceRefreshEntityParams',
    'SourceRenameNamespaceParams',
    'SourceRenameSymbolParams',
    'SourceResolveAddressParams',
    'SourceResolveAddressResultVariant2',
    'SourceResolveSymbolParams',
    'SourceResolveSymbolResultVariant2',
    'SourceSetBitFieldSizeParams',
    'SourceSetCommentParams',
    'SourceSetEnumValueParams',
    'SourceSetSymbolTypeParams',
    'SourceTreeParams',
    'SymbolReferencesParams',
    'SymbolReferencesResultItem',
    'TaskQueueControlParams',
    'TaskQueueControlResult',
    'TaskQueueEnqueueFunctionsParams',
    'TaskQueueEnqueueFunctionsResult',
    'TaskQueueListParams',
    'TaskQueueListResult',
    'TaskQueueListResultTasksItem',
    'TaskQueueRunsParams',
    'TaskQueueRunsResult',
    'TaskQueueRunsResultRunsItem',
    'TaskQueueStartDecompileAllResult',
    'TaskQueueStatusResult',
    'TaskQueueStatusResultBackfill',
    'TaskQueueStatusResultCounts',
    'TaskQueueStatusResultDecompilationWork',
    'TaskQueueStatusResultProjectDecompilationTaskVariant2',
    'TraceAnalysisCollectParams',
    'TraceAnalysisCollectResult',
    'TraceAnalysisExecutePlanParams',
    'TraceAnalysisTaskParams',
    'TraceRecorderProcessesResult',
    'TraceRecorderProcessesResultProcessesItem',
    'TraceRecorderProvidersParams',
    'TraceRecorderProvidersResult',
    'TraceRecorderProvidersResultProvider',
    'TraceRecorderProvidersResultProviderCapabilitiesItem',
    'TraceRecorderProvidersResultProviderCapabilitiesItemChoicesItem',
    'TraceRecorderStartParams',
    'TraceRecorderStartResult',
    'TraceRecorderStatusParams',
    'TraceRecorderStopParams',
    'TraceRecorderTargetsResult',
    'TraceRecorderTargetsResultTargetsItem',
    'TraceRecorderValidateParams',
    'TraceRecorderValidateParamsRequest',
    'TraceRecorderValidateParamsRequestTargetVariant1',
    'TraceRecorderValidateParamsRequestTargetVariant2',
    'TraceRecorderValidateResult',
    'TraceTestSnapshotCreateAllParams',
    'TraceTestSnapshotCreateParams',
    'TraceTestSnapshotCreateResult',
    'TraceTestSnapshotCreateResultTargetsItem',
    'TraceTestSnapshotCreateResultTargetsItemDiagnosticsItem',
    'TypeCreateParams',
    'TypeCreateResult',
    'TypeCreateResultImpact',
    'TypeDeleteParams',
    'TypeGetParams',
    'TypeGetResult',
    'TypeGetResultDependentsItem',
    'TypeGetResultEnumValuesItem',
    'TypeGetResultFieldsItem',
    'TypeGetResultFunctionSignatureVariant2',
    'TypeImpactParams',
    'TypeUpdateParams',
    'TypesGetParams',
    'TypesGetResultItem',
    'TypesGetResultItemFieldsItem',
    'TypesGetResultItemSourceFile',
    'TypesReportsGenerateParams',
    'TypesReportsGenerateResult',
    'TypesReportsGenerateResultReportsItem',
    'WorkspaceInitializeParams',
    'WorkspaceInitializeParamsProject',
    'WorkspaceInitializeResult',
    'WorkspaceInitializeResultFilesItem',
    'WorkspaceInitializeResultFilesItemMembersItem',
    'WorkspaceInitializeResultGeneration',
    'WorkspaceInitializeResultGenerationErrorsItem',
    'WorkspaceLoadParams',
    'WorkspaceLoadResult',
    'WorkspaceLoadResultFunctionsItem',
    'WorkspaceLoadResultImage',
    'WorkspaceLoadResultProject',
]
