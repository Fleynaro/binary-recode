"""Generate Shared Return flow evidence and verify both Ghidra callback contracts."""

from __future__ import annotations

import shutil
import os
import sys
import tempfile
from pathlib import Path

ANALYZER_NAME = "Shared Return Calls"
CONTIGUOUS_OPTION = "Assume Contiguous Functions Only"
SEED_FUNCTION_NAMES = (
    "shared_return_target",
    "shared_return_gap_source",
    "shared_return_gap_jump_source",
    "shared_return_gap_jump_before_boundary",
    "shared_return_gap_jump_boundary",
    "shared_return_instruction_trigger",
    "shared_return_late_reference_source",
    "shared_return_gap_terminal_source",
    "shared_return_gap_boundary",
    "shared_return_conditional_gap_source",
    "shared_return_conditional_gap_boundary",
    "shared_return_backward_body_owner",
)
SOURCE_FUNCTION_NAMES = (
    "shared_return_gap_source",
    "shared_return_gap_jump_source",
    "shared_return_gap_terminal_source",
    "shared_return_conditional_gap_source",
)


def import_and_reopen(project, input_path: Path):
    """Import and save once, then reopen the executable via project.openProgram."""
    from java.io import File

    imported = project.importProgram(File(str(input_path)))
    if imported is None:
        raise RuntimeError("Ghidra failed to import the executable")
    project.saveAs(imported, "/", input_path.name, True)
    project.close(imported)
    return project.openProgram("/", input_path.name, False)


def prepare_disassembly(program) -> None:
    """Disassemble executable bytes without submitting ordinary code-analysis work."""
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.program.model.address import AddressSet

    executable = AddressSet()
    for block in program.getMemory().getBlocks():
        if block.isExecute():
            executable.add(block.getStart(), block.getEnd())
    transaction = program.startTransaction("Prepare shared-return fixture disassembly")
    committed = False
    try:
        command = DisassembleCommand(executable, executable, False)
        command.enableCodeAnalysis(False)
        if not command.applyTo(program):
            raise RuntimeError(f"Disassembly failed: {command.getStatusMsg()}")
        committed = True
    finally:
        program.endTransaction(transaction, committed)


def seed_destination_functions(program) -> dict[str, object]:
    """Seed known targets, sources, and boundaries, leaving both gap targets for Java to decide."""
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.program.model.address import AddressSet

    symbols = program.getSymbolTable()
    seeded = {}
    for name in SEED_FUNCTION_NAMES:
        iterator = symbols.getSymbols(name)
        if not iterator.hasNext():
            raise RuntimeError(f"Fixture symbol was not imported: {name}")
        seeded[name] = iterator.next().getAddress()
    # Create known destinations and scan boundaries first so source creation cannot claim their bytes while following
    # tail jumps through the fixture's one-instruction thunk.
    creation_order = [
        "shared_return_target",
        "shared_return_gap_boundary",
        "shared_return_conditional_gap_boundary",
        "shared_return_gap_jump_before_boundary",
        "shared_return_gap_jump_boundary",
        *SOURCE_FUNCTION_NAMES,
        "shared_return_backward_body_owner",
    ]
    for name in creation_order:
        address = seeded[name]
        if program.getFunctionManager().getFunctionAt(address) is None:
            try:
                print(f"[fixture] creating seed {name} at 0x{int(address.getOffset()):016X}", flush=True)
                CreateFunctionCmd(address).applyTo(program)
            except Exception as error:
                # Keep overlap failures actionable by showing which function seed and body claimed the competing bytes.
                existing_functions = []
                iterator = program.getFunctionManager().getFunctions(True)
                while iterator.hasNext():
                    function = iterator.next()
                    existing_functions.append(
                        f"0x{int(function.getEntryPoint().getOffset()):016X}:{function.getName()}"
                        f"[{function.getBody().getMinAddress()}-{function.getBody().getMaxAddress()}]"
                    )
                raise RuntimeError(
                    f"Unable to seed {name} at 0x{int(address.getOffset()):016X}; "
                    f"existing functions={existing_functions}"
                ) from error
    for source_name in SOURCE_FUNCTION_NAMES:
        source_entry = seeded[source_name]
        source_function = program.getFunctionManager().getFunctionAt(source_entry)
        iterator = program.getListing().getInstructions(source_function.getBody(), True)
        source_jump = None
        while iterator.hasNext():
            instruction = iterator.next()
            flow_type = instruction.getFlowType()
            if not flow_type.isJump() or flow_type.isConditional():
                continue
            if any(reference.getReferenceType().isJump() for reference in instruction.getReferencesFrom()):
                if source_jump is None:
                    # Function creation may follow a source jump into an unseeded thunk; crop at the first
                    # source-side jump so the thunk's own terminal JMP does not extend the fixture body.
                    source_jump = instruction
        if source_jump is None:
            raise RuntimeError(f"The {source_name} fixture did not compile to an unconditional tail jump")
        # Function creation follows each tail jump and initially claims its target; this crop leaves the source body
        # local so the target remains an independently evaluated contiguous candidate.
        source_body = AddressSet(source_entry, source_jump.getMaxAddress())
        transaction = program.startTransaction(f"Constrain {source_name} fixture body")
        committed = False
        try:
            try:
                print(f"[fixture] cropping {source_name} body at 0x{int(source_entry.getOffset()):016X}", flush=True)
                source_function.setBody(source_body)
            except Exception as error:
                raise RuntimeError(
                    f"Unable to crop body for {source_name} at {source_entry}: {error}; "
                    f"requested range={source_body}"
                ) from error
            committed = True
        finally:
            program.endTransaction(transaction, committed)
    return seeded


def verify_shared_return_trigger_contract(program, source_entry) -> None:
    """Verify a code callback cannot discover a target unless it is already a function.

    @param program Ghidra fixture program whose gap source has decoded instructions but no target function.
    @param source_entry Entry address of the cropped one-range source function used to model staged disassembly.
    @raises RuntimeError if the instruction analyzer creates an unknown target after a body-only mutation.
    @sideeffects Temporarily extends and restores the source body's disjoint target range inside one transaction.
    """
    from ghidra.app.plugin.core.function import SharedReturnAnalyzer, SharedReturnJumpAnalyzer
    from ghidra.app.util.importer import MessageLog
    from ghidra.program.model.address import AddressSet
    from ghidra.util.task import TaskMonitor

    function_manager = program.getFunctionManager()
    source_function = function_manager.getFunctionAt(source_entry)
    if source_function is None:
        raise RuntimeError(f"Staged-disassembly source has no function at {source_entry}")
    target_entry = jump_target_for_function(program, source_entry)
    if function_manager.getFunctionAt(target_entry) is not None:
        raise RuntimeError(f"Staged-disassembly target was seeded before the trigger test: {target_entry}")
    if source_function.getBody().getNumAddressRanges() != 1:
        raise RuntimeError(
            f"Staged-disassembly source must begin with a single-range body: {source_function.getBody()}"
        )

    original_body = AddressSet(source_function.getBody())
    created_callback_scope = AddressSet()
    created_callback_scope.add(source_entry, source_entry)
    # The initial function-added callback sees only the original one-range body and cannot find the gap target.
    SharedReturnAnalyzer().added(program, created_callback_scope, TaskMonitor.DUMMY, MessageLog())
    if function_manager.getFunctionAt(target_entry) is not None:
        raise RuntimeError(f"Function-added callback created the staged target unexpectedly: {target_entry}")

    expanded_body = AddressSet(original_body)
    expanded_body.add(target_entry, target_entry)
    transaction = program.startTransaction("Extend shared-return source body after function creation")
    committed = False
    try:
        source_function.setBody(expanded_body)
        code_added_scope = AddressSet()
        # AutoAnalysisManager routes body changes to functionDefined(); this direct probe intentionally calls only the
        # instruction analyzer to confirm its narrower contract still ignores jumps to unknown function entries.
        # Use the source function's decoded flow reference to locate the precise instruction-set callback address.
        reference_sources = program.getReferenceManager().getReferenceSourceIterator(
            source_function.getBody(), True
        )
        jump_source = None
        while reference_sources.hasNext():
            candidate_source = reference_sources.next()
            candidate = program.getListing().getInstructionAt(candidate_source)
            if candidate is not None and candidate.getFlowType().isJump():
                for reference in candidate.getReferencesFrom():
                    if reference.getReferenceType().isJump() and reference.getToAddress() == target_entry:
                        jump_source = candidate_source
                        break
            if jump_source is not None:
                break
        if jump_source is None:
            raise RuntimeError(f"Staged-disassembly source has no jump to {target_entry}")
        code_added_scope.add(jump_source, jump_source)
        SharedReturnJumpAnalyzer().added(program, code_added_scope, TaskMonitor.DUMMY, MessageLog())
        if function_manager.getFunctionAt(target_entry) is not None:
            raise RuntimeError(f"Instruction callback created an unknown shared-return target: {target_entry}")
        committed = True
    finally:
        program.endTransaction(transaction, committed)

    transaction = program.startTransaction("Restore shared-return source body after trigger test")
    committed = False
    try:
        source_function.setBody(original_body)
        committed = True
    finally:
        program.endTransaction(transaction, committed)
    print(
        f"[fixture] body-expanded instruction callback left unknown jump target "
        f"0x{int(target_entry.getOffset()):016X} without a function",
        flush=True,
    )


def verify_instruction_callback_neighbor_discovery(input_path: Path) -> str:
    """Prove the Java instruction analyzer scans a known function's adjacent range.

    @param input_path PE fixture whose trigger jumps to an existing boundary and whose neighboring range contains an
        unconditional jump to an unseeded target.
    @return Markdown evidence describing the trigger, selected function, and target created after queued work drains.
    @raises RuntimeError when the callback contract or expected queued function creation differs from Ghidra.
    @sideeffects Creates and removes a temporary Ghidra project; all analysis options are disabled while the queued
        CreateFunctionCmd is drained so unrelated analyzers cannot create the target.
    """
    from ghidra.app.plugin.core.function import SharedReturnJumpAnalyzer
    from ghidra.app.util.importer import MessageLog
    from ghidra.framework.options import OptionType
    from ghidra.program.model.address import AddressSet
    from ghidra.util.task import TaskMonitor

    from ghidra.base.project import GhidraProject

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_instruction_callback_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "instruction_callback", False)
        program = import_and_reopen(project, input_path)
        prepare_disassembly(program)
        seeded = seed_destination_functions(program)
        trigger_source = seeded["shared_return_instruction_trigger"]
        selected_entry = seeded["shared_return_gap_jump_boundary"]
        candidate_source = seeded["shared_return_gap_jump_source"]
        candidate_target = jump_target_for_function(program, candidate_source)
        function_manager = program.getFunctionManager()
        trigger_instruction = program.getListing().getInstructionAt(trigger_source)
        if trigger_instruction is None:
            raise RuntimeError(f"Instruction trigger was not decoded at {trigger_source}")
        if function_manager.getFunctionAt(selected_entry) is None:
            raise RuntimeError(f"Instruction trigger destination was not seeded as a function: {selected_entry}")
        if function_manager.getFunctionAt(candidate_target) is not None:
            raise RuntimeError(f"Neighbor candidate was seeded before the trigger callback: {candidate_target}")
        trigger_reaches_boundary = any(
            reference.getReferenceType().isJump() and reference.getToAddress() == selected_entry
            for reference in trigger_instruction.getReferencesFrom()
        )
        if not trigger_reaches_boundary:
            raise RuntimeError(
                f"Instruction trigger at {trigger_source} does not jump to selected function {selected_entry}"
            )

        # Only the direct SharedReturnJumpAnalyzer callback may queue function work in this isolated project.
        options = project.getAnalysisOptions(program)
        for option_name in list(options.getOptionNames()):
            if options.getType(option_name) == OptionType.BOOLEAN_TYPE:
                options.setBoolean(option_name, False)
        analyzer = SharedReturnJumpAnalyzer()
        transaction = program.startTransaction("Run isolated Shared Return instruction callback")
        committed = False
        try:
            callback_scope = AddressSet(trigger_source, trigger_source)
            if not analyzer.added(program, callback_scope, TaskMonitor.DUMMY, MessageLog()):
                raise RuntimeError("Ghidra rejected the instruction analyzer callback")
            if function_manager.getFunctionAt(candidate_target) is not None:
                raise RuntimeError("The queued neighbor function became visible before analysis work was drained")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        # Ghidra queues CreateFunctionCmd from SharedReturnAnalysisCmd; drain that queue with analyzer options off.
        project.analyze(program)
        candidate_function = function_manager.getFunctionAt(candidate_target)
        if candidate_function is None:
            raise RuntimeError(
                f"SharedReturnJumpAnalyzer failed to create adjacent target {candidate_target} "
                f"from trigger {trigger_source}"
            )
        print(
            f"[fixture] instruction callback source=0x{int(trigger_source.getOffset()):016X}; "
            f"known target=0x{int(selected_entry.getOffset()):016X}; "
            f"adjacent target=0x{int(candidate_target.getOffset()):016X}; "
            "target created after queued command drain",
            flush=True,
        )
        return (
            "## Instruction Analyzer Callback Scope\n\n"
            f"- Code-added trigger: `0x{int(trigger_source.getOffset()):016X}`.\n"
            f"- Existing function reached by the trigger: `0x{int(selected_entry.getOffset()):016X}`.\n"
            f"- Unseeded jump found in that function's adjacent scan range: `0x{int(candidate_target.getOffset()):016X}`.\n"
            "- The target remained absent immediately after the callback and appeared after queued Ghidra work drained.\n"
            "- All global boolean analysis options were disabled while draining the queue, isolating this result to the "
            "explicit `SharedReturnJumpAnalyzer.added()` callback and its queued `CreateFunctionCmd`.\n"
        )
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)


def verify_precommit_instruction_callback_window(input_path: Path) -> str:
    """Show that a callback before its source instruction exists cannot discover its jump target.

    @param input_path PE fixture containing the same known-boundary trigger and adjacent unknown jump target used by
        the positive instruction-callback probe.
    @return Markdown evidence comparing a callback before disassembly with a second callback after disassembly.
    @raises RuntimeError when the pre-commit callback queues work, the post-commit callback fails, or the resulting
        target state differs from the expected callback-visibility contract.
    @sideeffects Creates and removes a temporary Ghidra project, clears and restores one fixture instruction, and drains
        the analyzer manager queue with unrelated analysis options disabled.
    """
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.app.plugin.core.function import SharedReturnJumpAnalyzer
    from ghidra.app.util.importer import MessageLog
    from ghidra.framework.options import OptionType
    from ghidra.program.model.address import AddressSet
    from ghidra.util.task import TaskMonitor

    from ghidra.base.project import GhidraProject

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_precommit_callback_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "precommit_callback", False)
        program = import_and_reopen(project, input_path)
        prepare_disassembly(program)
        seeded = seed_destination_functions(program)
        trigger_source = seeded["shared_return_instruction_trigger"]
        selected_entry = seeded["shared_return_gap_jump_boundary"]
        candidate_source = seeded["shared_return_gap_jump_source"]
        candidate_target = jump_target_for_function(program, candidate_source)
        function_manager = program.getFunctionManager()
        listing = program.getListing()
        trigger_instruction = listing.getInstructionAt(trigger_source)
        if trigger_instruction is None:
            raise RuntimeError(f"Instruction trigger was not decoded at {trigger_source}")
        if function_manager.getFunctionAt(selected_entry) is None:
            raise RuntimeError(f"Instruction trigger destination was not seeded as a function: {selected_entry}")
        if function_manager.getFunctionAt(candidate_target) is not None:
            raise RuntimeError(f"Neighbor candidate was seeded before the trigger callback: {candidate_target}")

        # Ghidra's instruction analyzer ignores a source that has a reference row but no Listing instruction. This
        # fixture removes only the code unit, invokes that exact callback window, then restores the instruction.
        transaction = program.startTransaction("Remove trigger instruction before callback")
        committed = False
        try:
            listing.clearCodeUnits(trigger_source, trigger_instruction.getMaxAddress(), False)
            if listing.getInstructionAt(trigger_source) is not None:
                raise RuntimeError(f"Unable to clear trigger instruction at {trigger_source}")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        options = project.getAnalysisOptions(program)
        for option_name in list(options.getOptionNames()):
            if options.getType(option_name) == OptionType.BOOLEAN_TYPE:
                options.setBoolean(option_name, False)
        analyzer = SharedReturnJumpAnalyzer()
        callback_scope = AddressSet(trigger_source, trigger_source)
        transaction = program.startTransaction("Run Shared Return callback before instruction commit")
        committed = False
        try:
            if not analyzer.added(program, callback_scope, TaskMonitor.DUMMY, MessageLog()):
                raise RuntimeError("Ghidra rejected the pre-commit instruction analyzer callback")
            if function_manager.getFunctionAt(candidate_target) is not None:
                raise RuntimeError("The pre-commit callback created the neighboring target unexpectedly")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        # Recreate the instruction without emitting another callback to model the gap between analysis notification
        # and Listing commit. A later callback is invoked separately to prove that the same target then becomes visible.
        disassemble = DisassembleCommand(trigger_source, None, False)
        disassemble.enableCodeAnalysis(False)
        if not disassemble.applyTo(program):
            raise RuntimeError(f"Unable to restore trigger instruction: {disassemble.getStatusMsg()}")
        restored_instruction = listing.getInstructionAt(trigger_source)
        if restored_instruction is None:
            raise RuntimeError(f"Disassembly did not restore trigger instruction at {trigger_source}")
        if function_manager.getFunctionAt(candidate_target) is not None:
            raise RuntimeError("Restoring the instruction without a callback created the neighboring target")

        transaction = program.startTransaction("Run Shared Return callback after instruction commit")
        committed = False
        try:
            if not analyzer.added(program, callback_scope, TaskMonitor.DUMMY, MessageLog()):
                raise RuntimeError("Ghidra rejected the post-commit instruction analyzer callback")
            if function_manager.getFunctionAt(candidate_target) is not None:
                raise RuntimeError("The post-commit target became visible before queued work was drained")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        project.analyze(program)
        if function_manager.getFunctionAt(candidate_target) is None:
            raise RuntimeError(
                f"The post-commit callback failed to create adjacent target {candidate_target} "
                f"from trigger {trigger_source}"
            )
        print(
            f"[fixture] precommit callback saw no instruction at 0x{int(trigger_source.getOffset()):016X}; "
            f"target 0x{int(candidate_target.getOffset()):016X} remained absent until a post-commit callback",
            flush=True,
        )
        return (
            "## Instruction Callback Visibility Window\n\n"
            f"- Trigger source: `0x{int(trigger_source.getOffset()):016X}`.\n"
            f"- Existing boundary reached by the trigger: `0x{int(selected_entry.getOffset()):016X}`.\n"
            f"- Adjacent unknown jump target: `0x{int(candidate_target.getOffset()):016X}`.\n"
            "- The callback invoked while the trigger instruction was absent left the target absent.\n"
            "- Restoring the instruction without a callback still left the target absent.\n"
            "- A callback after the instruction was present queued the target, which appeared after manager work drained.\n"
            "- This isolates instruction visibility as a prerequisite; it does not establish why a production callback "
            "was or was not reissued after disassembly.\n"
        )
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)


def verify_separate_instruction_callback_scopes(input_path: Path) -> str:
    """Prove two Java code-added callbacks cannot combine a missing and a later jump reference.

    @param input_path PE fixture with a trigger to a known boundary and an adjacent jump to an unknown target.
    @return Markdown evidence that the target remains absent after both callbacks run separately.
    @raises RuntimeError if clearing the delayed source or either separate callback violates Ghidra's analyzer contract.
    @sideeffects Creates and removes a temporary Ghidra project, temporarily removes and restores one source function
        and its instruction, and drains queued analyzer work with unrelated boolean options disabled.
    """
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.app.plugin.core.function import SharedReturnJumpAnalyzer
    from ghidra.app.util.importer import MessageLog
    from ghidra.framework.options import OptionType
    from ghidra.program.model.address import AddressSet
    from ghidra.program.model.symbol import RefType, SourceType
    from ghidra.util.task import TaskMonitor

    from ghidra.base.project import GhidraProject

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_callback_batches_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "callback_batches", False)
        program = import_and_reopen(project, input_path)
        prepare_disassembly(program)
        seeded = seed_destination_functions(program)
        trigger_source = seeded["shared_return_instruction_trigger"]
        selected_entry = seeded["shared_return_gap_jump_boundary"]
        delayed_source = seeded["shared_return_gap_jump_source"]
        delayed_target = jump_target_for_function(program, delayed_source)
        function_manager = program.getFunctionManager()
        listing = program.getListing()
        reference_manager = program.getReferenceManager()
        delayed_instruction = listing.getInstructionAt(delayed_source)
        if delayed_instruction is None:
            raise RuntimeError(f"Delayed candidate source was not decoded at {delayed_source}")
        if function_manager.getFunctionAt(selected_entry) is None:
            raise RuntimeError(f"Known trigger destination is not a function at {selected_entry}")
        if function_manager.getFunctionAt(delayed_target) is not None:
            raise RuntimeError(f"Delayed candidate target was seeded before the callback test: {delayed_target}")

        # Keep every reference to this target absent through the earlier known-target callback so unrelated fixture
        # sources cannot accidentally create the same candidate before its staged source is restored.
        transaction = program.startTransaction("Remove delayed shared-return source before first callback")
        committed = False
        try:
            if not function_manager.removeFunction(delayed_source):
                raise RuntimeError(f"Unable to remove the delayed source function at {delayed_source}")
            for reference in list(reference_manager.getReferencesTo(delayed_target)):
                if reference.getReferenceType().isFlow():
                    reference_manager.delete(reference)
            listing.clearCodeUnits(delayed_source, delayed_instruction.getMaxAddress(), False)
            if listing.getInstructionAt(delayed_source) is not None:
                raise RuntimeError(f"Unable to clear delayed source instruction at {delayed_source}")
            if len(reference_manager.getFlowReferencesFrom(delayed_source)) != 0:
                raise RuntimeError(f"Clearing the delayed source retained a stale flow reference at {delayed_source}")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        options = project.getAnalysisOptions(program)
        for option_name in list(options.getOptionNames()):
            if options.getType(option_name) == OptionType.BOOLEAN_TYPE:
                options.setBoolean(option_name, False)
        analyzer = SharedReturnJumpAnalyzer()

        # The first callback has a known destination but cannot observe the later source's absent Listing reference.
        first_callback = AddressSet(trigger_source, trigger_source)
        if not analyzer.added(program, first_callback, TaskMonitor.DUMMY, MessageLog()):
            raise RuntimeError("Ghidra rejected the first, known-target instruction callback")
        project.analyze(program)
        if function_manager.getFunctionAt(delayed_target) is not None:
            raise RuntimeError(f"The first callback created a target whose jump source was not yet present")

        disassemble = DisassembleCommand(delayed_source, None, False)
        disassemble.enableCodeAnalysis(False)
        if not disassemble.applyTo(program):
            raise RuntimeError(f"Unable to restore delayed source instruction: {disassemble.getStatusMsg()}")
        if listing.getInstructionAt(delayed_source) is None:
            raise RuntimeError(f"Disassembly did not restore the delayed source at {delayed_source}")
        transaction = program.startTransaction("Restore delayed source flow reference")
        committed = False
        try:
            reference_manager.addMemoryReference(
                delayed_source, delayed_target, RefType.UNCONDITIONAL_JUMP, SourceType.ANALYSIS, 0
            )
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        # This later callback sees a jump to an unknown target, so the Java instruction analyzer has no target function
        # address with which to invoke SharedReturnAnalysisCmd.
        second_callback = AddressSet(delayed_source, delayed_source)
        if not analyzer.added(program, second_callback, TaskMonitor.DUMMY, MessageLog()):
            raise RuntimeError("Ghidra rejected the second, unknown-target instruction callback")
        project.analyze(program)
        if function_manager.getFunctionAt(delayed_target) is not None:
            raise RuntimeError(f"Separate code-added callbacks unexpectedly created {delayed_target}")

        print(
            f"[fixture] separate callbacks left 0x{int(delayed_target.getOffset()):016X} absent; "
            "the existing single-callback neighbor fixture provides the positive control",
            flush=True,
        )
        return (
            "## Separate Code-Added Callback Scopes\n\n"
            f"- Earlier known-target trigger: `0x{int(trigger_source.getOffset()):016X}`.\n"
            f"- Delayed jump source and target: `0x{int(delayed_source.getOffset()):016X}` -> "
            f"`0x{int(delayed_target.getOffset()):016X}`.\n"
            "- The first callback ran before the delayed jump instruction existed and left the target absent.\n"
            "- The second callback saw only a jump to an unknown target and also left it absent.\n"
            "- The existing `Instruction Analyzer Callback Scope` positive fixture creates this target when its known-target "
            "callback runs after the jump reference is present.\n"
        )
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)

def verify_owned_forward_thunk_target(input_path: Path) -> str:
    """Verify Ghidra creates an unowned decoded jump target while creating a wrapper inside an owner's body.

    @param input_path PE fixture where an ordinary owner reaches a forward direct-jump wrapper and its target.
    @return Markdown evidence containing the raw wrapper body and final owner, wrapper, and target bodies.
    @raises RuntimeError if the fixture topology or Ghidra's thunk-target side effect differs from expectations.
    @sideeffects Creates and removes a temporary project, disassembles the fixture, and executes two function commands.
    """
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.base.project import GhidraProject
    from ghidra.util.task import TaskMonitor

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_owned_forward_thunk_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "owned_forward_thunk", False)
        program = import_and_reopen(project, input_path)
        prepare_disassembly(program)
        symbols = program.getSymbolTable()
        addresses = {}
        for name in (
            "shared_return_owned_forward_thunk_owner",
            "shared_return_owned_forward_thunk_wrapper",
            "shared_return_owned_forward_thunk_target",
        ):
            iterator = symbols.getSymbols(name)
            if not iterator.hasNext():
                raise RuntimeError(f"Owned-forward-thunk fixture symbol was not imported: {name}")
            addresses[name] = iterator.next().getAddress()

        owner_entry = addresses["shared_return_owned_forward_thunk_owner"]
        wrapper_entry = addresses["shared_return_owned_forward_thunk_wrapper"]
        target_entry = addresses["shared_return_owned_forward_thunk_target"]
        if not owner_entry.compareTo(wrapper_entry) < 0 or not wrapper_entry.compareTo(target_entry) < 0:
            raise RuntimeError(
                f"Owned-forward-thunk fixture order is invalid: owner={owner_entry}, "
                f"wrapper={wrapper_entry}, target={target_entry}"
            )

        function_manager = program.getFunctionManager()
        if not CreateFunctionCmd(owner_entry).applyTo(program):
            raise RuntimeError(f"Ghidra could not create the body owner at {owner_entry}")
        owner = function_manager.getFunctionAt(owner_entry)
        if owner is None or not owner.getBody().contains(wrapper_entry) or not owner.getBody().contains(target_entry):
            raise RuntimeError(
                f"Owner did not acquire both wrapper and target before the side effect: {owner.getBody() if owner else None}"
            )
        if function_manager.getFunctionAt(target_entry) is not None:
            raise RuntimeError(f"Target unexpectedly has an exact function before wrapper creation: {target_entry}")

        raw_wrapper_body = CreateFunctionCmd.getFunctionBody(program, wrapper_entry, TaskMonitor.DUMMY)
        if not raw_wrapper_body.contains(target_entry):
            raise RuntimeError(f"Raw wrapper flow body did not reach the local target: {raw_wrapper_body}")
        if not CreateFunctionCmd(wrapper_entry).applyTo(program):
            raise RuntimeError(f"Ghidra could not create the interior wrapper at {wrapper_entry}")

        wrapper = function_manager.getFunctionAt(wrapper_entry)
        target = function_manager.getFunctionAt(target_entry)
        if wrapper is None or target is None:
            raise RuntimeError(
                f"CreateFunctionCmd did not create both the wrapper and target: wrapper={wrapper}, target={target}"
            )
        if not wrapper.isThunk():
            raise RuntimeError(f"Created wrapper was not recognized as a thunk: {wrapper}")
        thunk_target = wrapper.getThunkedFunction(True)
        if thunk_target is None or thunk_target.getEntryPoint() != target_entry:
            raise RuntimeError(f"Wrapper thunk target mismatch: expected {target_entry}, found {thunk_target}")
        if owner.getBody().contains(wrapper_entry) or owner.getBody().contains(target_entry):
            raise RuntimeError(f"Owner did not relinquish the wrapper/target bytes: {owner.getBody()}")

        owner_body = str(owner.getBody())
        wrapper_body = str(wrapper.getBody())
        target_body = str(target.getBody())
        print(
            f"[owned-forward-thunk] owner={owner_entry}; wrapper={wrapper_entry}; target={target_entry}; "
            f"raw_wrapper_body={raw_wrapper_body}; owner_body={owner_body}; wrapper_body={wrapper_body}; "
            f"target_body={target_body}; wrapper_thunk={wrapper.isThunk()}",
            flush=True,
        )
        return (
            "## Owned Forward Thunk Target Creation\n\n"
            f"- Existing body owner: `{owner_entry}`; body before wrapper creation contains both wrapper and target.\n"
            f"- Wrapper entry: `{wrapper_entry}`; local target: `{target_entry}`; exact target function initially absent.\n"
            f"- Raw `CreateFunctionCmd.getFunctionBody()` for the wrapper: `{raw_wrapper_body}`.\n"
            f"- Owner body after creation: `{owner_body}`.\n"
            f"- Wrapper body after creation: `{wrapper_body}`; thunk target resolves to `{target_entry}`.\n"
            f"- Target body created as a side effect: `{target_body}`.\n"
        )
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)


def verify_nested_thunk_after_outer_body_carve(input_path: Path) -> str:
    """Verify CreateFunctionCmd carves the outer candidate body before recursively resolving nested thunks.

    @param input_path PE fixture whose owner initially contains outer, target, and inner thunk instructions.
    @return Concise evidence for the Java-created owner, outer thunk, inner thunk, and leaf target.
    @raises RuntimeError if Ghidra does not release the complete candidate interval before resolving the chain.
    @sideeffects Creates and removes a temporary Ghidra project, disassembles the fixture, and creates two functions.
    """
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.base.project import GhidraProject
    from ghidra.util.task import TaskMonitor

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_nested_thunk_carve_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "nested_thunk_carve", False)
        program = import_and_reopen(project, input_path)
        prepare_disassembly(program)
        symbol_table = program.getSymbolTable()
        names = (
            "shared_return_nested_thunk_owner",
            "shared_return_nested_thunk_outer",
            "shared_return_nested_thunk_target",
            "shared_return_nested_thunk_inner",
        )
        addresses = {}
        for name in names:
            symbols = symbol_table.getSymbols(name)
            if not symbols.hasNext():
                raise RuntimeError(f"Nested-thunk fixture symbol was not imported: {name}")
            addresses[name] = symbols.next().getAddress()

        owner_entry = addresses[names[0]]
        outer_entry = addresses[names[1]]
        target_entry = addresses[names[2]]
        inner_entry = addresses[names[3]]
        if not (
            owner_entry.compareTo(outer_entry) < 0
            and outer_entry.compareTo(target_entry) < 0
            and target_entry.compareTo(inner_entry) < 0
        ):
            raise RuntimeError(
                f"Nested-thunk fixture order is invalid: owner={owner_entry}, outer={outer_entry}, "
                f"target={target_entry}, inner={inner_entry}"
            )

        function_manager = program.getFunctionManager()
        if not CreateFunctionCmd(owner_entry).applyTo(program):
            raise RuntimeError(f"Ghidra could not create the nested-thunk body owner at {owner_entry}")
        owner = function_manager.getFunctionAt(owner_entry)
        if owner is None or not all(owner.getBody().contains(address) for address in (outer_entry, target_entry, inner_entry)):
            raise RuntimeError(
                f"Body owner did not acquire the complete candidate chain: {owner.getBody() if owner else None}"
            )

        raw_outer_body = CreateFunctionCmd.getFunctionBody(program, outer_entry, TaskMonitor.DUMMY)
        if not all(raw_outer_body.contains(address) for address in (target_entry, inner_entry)):
            raise RuntimeError(f"Outer flow body did not reach both nested thunk instructions: {raw_outer_body}")
        if not CreateFunctionCmd(outer_entry).applyTo(program):
            raise RuntimeError(f"Ghidra could not create the outer thunk at {outer_entry}")

        outer = function_manager.getFunctionAt(outer_entry)
        inner = function_manager.getFunctionAt(inner_entry)
        target = function_manager.getFunctionAt(target_entry)
        if outer is None or inner is None or target is None:
            raise RuntimeError(f"Incomplete Java thunk chain: outer={outer}, inner={inner}, target={target}")
        outer_target = outer.getThunkedFunction(False)
        inner_target = inner.getThunkedFunction(False)
        if not outer.isThunk() or outer_target is None or outer_target.getEntryPoint() != inner_entry:
            raise RuntimeError(f"Outer function did not thunk to the inner entry: {outer_target}")
        if not inner.isThunk() or inner_target is None or inner_target.getEntryPoint() != target_entry:
            raise RuntimeError(f"Inner function did not thunk to the leaf target: {inner_target}")
        if any(owner.getBody().contains(address) for address in (outer_entry, target_entry, inner_entry)):
            raise RuntimeError(f"Original owner still claims bytes transferred to the thunk chain: {owner.getBody()}")

        result = (
            f"[nested-thunk-carve] owner={owner_entry}; outer={outer_entry}; target={target_entry}; "
            f"inner={inner_entry}; outer_thunk={outer.isThunk()}->{outer_target.getEntryPoint()}; "
            f"inner_thunk={inner.isThunk()}->{inner_target.getEntryPoint()}; "
            f"owner_body={owner.getBody()}; outer_body={outer.getBody()}; inner_body={inner.getBody()}; "
            f"target_body={target.getBody()}; raw_outer_body={raw_outer_body}"
        )
        print(result, flush=True)
        return result
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)


def verify_later_owner_target_preserved(input_path: Path) -> str:
    """Verify a later owner's target remains owned when a lower wrapper is created.

    @param input_path PE fixture with wrapper < owner entry < direct-jump target.
    @return Markdown evidence for the preserved target ownership after creating the wrapper.
    @raises RuntimeError if the setup or Ghidra's later-owner carve behavior differs from expectations.
    @sideeffects Creates and removes a temporary project, disassembles the fixture, and executes two function commands.
    """
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.base.project import GhidraProject
    from ghidra.util.task import TaskMonitor

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_later_owner_thunk_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "later_owner_thunk", False)
        program = import_and_reopen(project, input_path)
        prepare_disassembly(program)
        symbols = program.getSymbolTable()
        addresses = {}
        for name in (
            "shared_return_later_owner_thunk_wrapper",
            "shared_return_later_owner_thunk_owner",
            "shared_return_later_owner_thunk_target",
        ):
            iterator = symbols.getSymbols(name)
            if not iterator.hasNext():
                raise RuntimeError(f"Later-owner-thunk fixture symbol was not imported: {name}")
            addresses[name] = iterator.next().getAddress()

        wrapper_entry = addresses["shared_return_later_owner_thunk_wrapper"]
        owner_entry = addresses["shared_return_later_owner_thunk_owner"]
        target_entry = addresses["shared_return_later_owner_thunk_target"]
        if not wrapper_entry.compareTo(owner_entry) < 0 or not owner_entry.compareTo(target_entry) < 0:
            raise RuntimeError(
                f"Later-owner-thunk fixture order is invalid: wrapper={wrapper_entry}, "
                f"owner={owner_entry}, target={target_entry}"
            )

        function_manager = program.getFunctionManager()
        if not CreateFunctionCmd(owner_entry).applyTo(program):
            raise RuntimeError(f"Ghidra could not create the later body owner at {owner_entry}")
        owner = function_manager.getFunctionAt(owner_entry)
        if owner is None or not owner.getBody().contains(target_entry):
            raise RuntimeError(
                f"Later owner did not acquire its direct-jump target: {owner.getBody() if owner else None}"
            )
        if function_manager.getFunctionAt(target_entry) is not None:
            raise RuntimeError(f"Target unexpectedly has an exact function before wrapper creation: {target_entry}")

        raw_wrapper_body = CreateFunctionCmd.getFunctionBody(program, wrapper_entry, TaskMonitor.DUMMY)
        if not raw_wrapper_body.contains(target_entry):
            raise RuntimeError(f"Raw wrapper flow body did not reach the local target: {raw_wrapper_body}")
        if not CreateFunctionCmd(wrapper_entry).applyTo(program):
            raise RuntimeError(f"Ghidra could not create the lower wrapper at {wrapper_entry}")

        wrapper = function_manager.getFunctionAt(wrapper_entry)
        target = function_manager.getFunctionAt(target_entry)
        if wrapper is None or target is not None:
            raise RuntimeError(f"Unexpected function results: wrapper={wrapper}, exact target={target}")
        if wrapper.isThunk():
            raise RuntimeError(f"Wrapper became a thunk despite its target remaining owned: {wrapper}")
        if owner.getBody().contains(wrapper_entry) or not owner.getBody().contains(target_entry):
            raise RuntimeError(f"Later-owner carve changed the wrong bytes: owner body={owner.getBody()}")
        if wrapper.getBody().contains(target_entry):
            raise RuntimeError(f"New wrapper retained bytes still owned by the later function: {wrapper.getBody()}")

        print(
            f"[later-owner-thunk] wrapper={wrapper_entry}; owner={owner_entry}; target={target_entry}; "
            f"raw_wrapper_body={raw_wrapper_body}; owner_body={owner.getBody()}; "
            f"wrapper_body={wrapper.getBody()}; exact_target_present={target is not None}; "
            f"wrapper_thunk={wrapper.isThunk()}",
            flush=True,
        )
        return (
            "## Target Beyond a Later Owner Entry\n\n"
            f"- Wrapper entry: `{wrapper_entry}`; later owner: `{owner_entry}`; jump target: `{target_entry}`.\n"
            f"- Raw `CreateFunctionCmd.getFunctionBody()` contains the target: `true`.\n"
            f"- Owner body after creating the wrapper: `{owner.getBody()}`; it retains the target and releases the wrapper.\n"
            f"- Wrapper body: `{wrapper.getBody()}`; thunk: `false`; exact target function remains absent.\n"
        )
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)


def verify_forward_disjoint_body_overlap(input_path: Path) -> str:
    """Compare Ghidra's body ownership when a lower candidate reaches a higher owner's disjoint range.

    @param input_path PE fixture with a conditional candidate below an owner whose direct jump reaches a later range.
    @return Markdown evidence listing the owner and candidate body ranges after ordered function creation.
    @raises RuntimeError if symbols are missing, owner setup fails, or the expected ownership invariant is violated.
    @sideeffects Creates and removes a temporary project, disassembles the fixture, and creates two functions in order.
    """
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.base.project import GhidraProject
    from ghidra.util.task import TaskMonitor

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_forward_body_overlap_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "forward_body_overlap", False)
        program = import_and_reopen(project, input_path)
        prepare_disassembly(program)
        symbols = program.getSymbolTable()
        addresses = {}
        for name in (
            "shared_return_forward_body_candidate",
            "shared_return_forward_body_owner",
            "shared_return_forward_body_target",
        ):
            iterator = symbols.getSymbols(name)
            if not iterator.hasNext():
                raise RuntimeError(f"Forward-body fixture symbol was not imported: {name}")
            addresses[name] = iterator.next().getAddress()

        candidate = addresses["shared_return_forward_body_candidate"]
        owner_entry = addresses["shared_return_forward_body_owner"]
        target = addresses["shared_return_forward_body_target"]
        if not candidate.compareTo(owner_entry) < 0 or not owner_entry.compareTo(target) < 0:
            raise RuntimeError(
                f"Forward-body fixture order is invalid: candidate={candidate}, owner={owner_entry}, target={target}"
            )

        function_manager = program.getFunctionManager()
        if not CreateFunctionCmd(owner_entry).applyTo(program):
            raise RuntimeError(f"Ghidra could not create the forward-body owner at {owner_entry}")
        owner = function_manager.getFunctionAt(owner_entry)
        if owner is None or not owner.getBody().contains(target) or owner.getBody().getNumAddressRanges() < 2:
            raise RuntimeError(
                f"Owner did not acquire the expected disjoint target range: {owner.getBody() if owner else None}"
            )

        # Function creation follows only code already in the Listing, then carves body overlaps. Record this raw walk
        # separately so an exact Function-symbol boundary at a secondary body range cannot be mistaken for carving.
        raw_candidate_body = CreateFunctionCmd.getFunctionBody(program, candidate, TaskMonitor.DUMMY)
        target_symbol = symbols.getPrimarySymbol(target)
        target_symbol_type = str(target_symbol.getSymbolType()) if target_symbol is not None else "none"

        if not CreateFunctionCmd(candidate).applyTo(program):
            raise RuntimeError(f"Ghidra could not create the lower candidate at {candidate}")
        candidate_function = function_manager.getFunctionAt(candidate)
        if candidate_function is None:
            raise RuntimeError(f"Ghidra did not publish the candidate function at {candidate}")
        target_owner = function_manager.getFunctionContaining(target)
        if target_owner is None or target_owner.getEntryPoint() != owner_entry:
            raise RuntimeError(
                f"The higher owner lost its forward disjoint target after lower candidate creation: {target_owner}"
            )
        if candidate_function.getBody().contains(target):
            raise RuntimeError(
                f"The lower candidate unexpectedly retained the already-owned target in its body: "
                f"{candidate_function.getBody()}"
            )

        owner_body = str(owner.getBody())
        candidate_body = str(candidate_function.getBody())
        print(
            f"[forward-body-overlap] candidate={candidate}; owner={owner_entry}; target={target}; "
            f"target_symbol_type={target_symbol_type}; raw_candidate_body={raw_candidate_body}; "
            f"owner_body={owner_body}; candidate_body={candidate_body}",
            flush=True,
        )
        return (
            "## Lower Candidate Versus Higher Owner Body Overlap\n\n"
            f"- Candidate entry: `{candidate}`.\n"
            f"- Existing owner entry: `{owner_entry}`.\n"
            f"- Shared conditional target: `{target}`.\n"
            f"- Primary symbol type at the owner's secondary range: `{target_symbol_type}`.\n"
            f"- Candidate body before overlap carving: `{raw_candidate_body}`.\n"
            f"- Raw flow walk contains the shared target: `{raw_candidate_body.contains(target)}`.\n"
            f"- Owner body after setup: `{owner_body}`.\n"
            f"- Candidate body after creation: `{candidate_body}`.\n"
            "- Ghidra retained the forward disjoint range on the higher owner and excluded it from the lower candidate.\n"
        )
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)

def verify_thunk_placeholder_body_repair(
    input_path: Path,
    wrapper_symbol_name: str = "shared_return_thunk_placeholder_wrapper",
    report_heading: str = "Thunk Placeholder Body Repair",
    require_backward_target_flow: bool = False,
    require_interleaved_target_ownership: bool = False,
) -> str:
    """Record Ghidra body repair when resolving a placeholder creates its local thunk target during the operation.

    @param input_path PE fixture with a direct-jump wrapper and an undiscovered conditional target body.
    @param wrapper_symbol_name Exported wrapper label that identifies the placeholder to seed.
    @param report_heading Markdown section title used to distinguish repair topologies in the generated report.
    @param require_backward_target_flow True when a conditional target edge must reach an address below the wrapper.
    @param require_interleaved_target_ownership True when target-owned code lies between the wrapper and target.
    @return Markdown evidence containing the pre-fixup candidate body and post-repair wrapper/target bodies.
    @raises RuntimeError if the wrapper export, instructions, or one-byte placeholder setup is invalid.
    @sideeffects Creates and removes a temporary project, disassembles the fixture, inserts one placeholder function,
        and invokes Ghidra's real CreateFunctionCmd.fixupFunctionBody() in a program transaction.
    """
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.base.project import GhidraProject
    from ghidra.program.model.address import AddressSet
    from ghidra.program.model.symbol import SourceType
    from ghidra.util.task import TaskMonitor

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_thunk_placeholder_repair_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "thunk_placeholder_repair", False)
        program = import_and_reopen(project, input_path)
        prepare_disassembly(program)

        symbols = program.getSymbolTable()
        wrapper_symbols = symbols.getSymbols(wrapper_symbol_name)
        if not wrapper_symbols.hasNext():
            raise RuntimeError(f"Thunk-placeholder fixture wrapper export was not imported: {wrapper_symbol_name}")
        wrapper_entry = wrapper_symbols.next().getAddress()
        function_manager = program.getFunctionManager()
        placeholder = function_manager.getFunctionAt(wrapper_entry)
        placeholder_source = "manually seeded by the fixture probe"
        if placeholder is not None:
            # The unwind table intentionally makes PE import seed the same one-byte provider placeholder seen in GTA5.
            # Reusing it keeps this regression on Ghidra's real provider path instead of manufacturing a duplicate.
            if placeholder.isThunk() or placeholder.getBody().getNumAddresses() != 1:
                raise RuntimeError(
                    f"Wrapper provider function is not a one-byte non-thunk placeholder: "
                    f"{wrapper_entry}; name={placeholder.getName()}; thunk={placeholder.isThunk()}; "
                    f"body={placeholder.getBody()}"
                )
            placeholder_source = "PE-imported one-byte provider placeholder"

        listing = program.getListing()
        wrapper_instruction = listing.getInstructionAt(wrapper_entry)
        if wrapper_instruction is None:
            raise RuntimeError(f"Wrapper JMP was not disassembled at {wrapper_entry}")
        target = next(
            (
                reference.getToAddress()
                for reference in wrapper_instruction.getReferencesFrom()
                if reference.getReferenceType().isUnConditional() and reference.getReferenceType().isJump()
            ),
            None,
        )
        if target is None or listing.getInstructionAt(target) is None:
            raise RuntimeError(f"Wrapper has no decoded unconditional JMP target: {wrapper_entry}")
        target_instruction = listing.getInstructionAt(target)
        secondary_target = None
        if target_instruction is not None:
            secondary_target = next(
                (
                    reference.getToAddress()
                    for reference in target_instruction.getReferencesFrom()
                    if reference.getReferenceType().isJump()
                ),
                None,
            )
        secondary_function_before = (
            function_manager.getFunctionAt(secondary_target) if secondary_target is not None else None
        )
        secondary_symbol_before = (
            symbols.getPrimarySymbol(secondary_target) if secondary_target is not None else None
        )
        target_candidate_body_before = CreateFunctionCmd.getFunctionBody(
            program, target, False, TaskMonitor.DUMMY
        )
        if require_interleaved_target_ownership:
            if secondary_target is None or not wrapper_entry.compareTo(secondary_target) < 0 or not secondary_target.compareTo(target) < 0:
                raise RuntimeError(
                    f"Interleaved body fixture lacks a target branch into the wrapper-to-target interval: "
                    f"wrapper={wrapper_entry}; target={target}; secondary={secondary_target}"
                )
            if function_manager.getFunctionAt(target) is None and not CreateFunctionCmd(target).applyTo(program):
                raise RuntimeError(f"Could not precreate referenced target function at {target}")
            target_before = function_manager.getFunctionAt(target)
            if target_before is None or not target_before.getBody().contains(secondary_target):
                raise RuntimeError(
                    f"Precreated target did not own its interleaved instruction: "
                    f"target={target}; secondary={secondary_target}; body={target_before.getBody() if target_before else None}"
                )
        pre_fixup_body = CreateFunctionCmd.getFunctionBody(program, wrapper_entry, False, TaskMonitor.DUMMY)
        backward_target = None
        if require_backward_target_flow:
            target_instruction = listing.getInstructionAt(target)
            backward_target = next(
                (
                    reference.getToAddress()
                    for reference in target_instruction.getReferencesFrom()
                    if reference.getReferenceType().isJump() and reference.getReferenceType().isConditional()
                ),
                None,
            )
            if backward_target is None or backward_target.compareTo(wrapper_entry) >= 0:
                raise RuntimeError(
                    f"Target has no conditional branch below the wrapper: wrapper={wrapper_entry}; target={target}"
                )

        target_symbol = symbols.getPrimarySymbol(target)
        target_before_repair = function_manager.getFunctionAt(target)
        if not require_interleaved_target_ownership and target_before_repair is not None:
            raise RuntimeError(f"Thunk target was already a function before wrapper repair: {target}")
        if placeholder is None:
            # Fixtures without PE unwind metadata still need an explicit placeholder to exercise the same repair API.
            placeholder_body = AddressSet(wrapper_entry, wrapper_entry)
            transaction_id = program.startTransaction("Seed one-byte thunk placeholder for body repair")
            committed = False
            try:
                placeholder = listing.createFunction(
                    "FUN_" + str(wrapper_entry),
                    program.getGlobalNamespace(),
                    wrapper_entry,
                    placeholder_body,
                    SourceType.DEFAULT,
                )
                if placeholder is None:
                    raise RuntimeError(f"Ghidra could not seed the one-byte wrapper placeholder at {wrapper_entry}")
                committed = True
            finally:
                program.endTransaction(transaction_id, committed)

        transaction_id = program.startTransaction("Repair thunk placeholder body")
        committed = False
        try:
            repaired = CreateFunctionCmd.fixupFunctionBody(program, placeholder, TaskMonitor.DUMMY)
            committed = True
        finally:
            program.endTransaction(transaction_id, committed)

        wrapper_after = function_manager.getFunctionAt(wrapper_entry)
        target_after = function_manager.getFunctionAt(target)
        secondary_function_after = (
            function_manager.getFunctionAt(secondary_target) if secondary_target is not None else None
        )
        secondary_symbol_after = (
            symbols.getPrimarySymbol(secondary_target) if secondary_target is not None else None
        )
        if wrapper_after is None:
            raise RuntimeError(f"Wrapper disappeared while repairing its placeholder body: {wrapper_entry}")
        wrapper_body = str(wrapper_after.getBody())
        target_body = str(target_after.getBody()) if target_after is not None else "no exact target function"
        if require_interleaved_target_ownership:
            if target_after is None or not target_after.getBody().contains(secondary_target):
                raise RuntimeError(
                    f"Referenced function did not retain its interleaved body instruction: "
                    f"wrapper={wrapper_entry}; target={target}; secondary={secondary_target}; "
                    f"candidate_body={pre_fixup_body}; target_body={target_body}; "
                    f"target_instruction={target_instruction}; "
                    f"target_references={[str(reference) for reference in target_instruction.getReferencesFrom()]}"
                )
            if wrapper_after.getBody().getNumAddresses() != wrapper_instruction.getLength():
                raise RuntimeError(
                    f"Resolved thunk retained target-owned instructions in its body: "
                    f"wrapper={wrapper_entry}; body={wrapper_body}; target_body={target_body}"
                )
        symbol_state = (
            f"{target_symbol.getSymbolType()}:{target_symbol.getName()}" if target_symbol is not None else "no symbol"
        )
        print(
            f"[thunk-placeholder-repair] wrapper={wrapper_entry}; target={target}; target_symbol={symbol_state}; "
            f"target_before_repair={'present' if target_before_repair is not None else 'absent'}; "
            f"candidate_body={pre_fixup_body}; backward_target={backward_target}; secondary_target={secondary_target}; "
            f"repair_result={repaired}; "
            f"wrapper_thunk={wrapper_after.isThunk()}; wrapper_body={wrapper_body}; target_body={target_body}; "
            f"secondary_target={secondary_target}; "
            f"secondary_function_before={secondary_function_before}; "
            f"secondary_function_after={secondary_function_after}; "
            f"secondary_symbol_before={secondary_symbol_before}; secondary_symbol_after={secondary_symbol_after}; "
            f"target_candidate_body_before={target_candidate_body_before}; "
            f"secondary_in_target_body={target_after.getBody().contains(secondary_target) if target_after and secondary_target else False}",
            flush=True,
        )
        return (
            f"## {report_heading}\n\n"
            f"- Wrapper entry: `{wrapper_entry}`.\n"
            f"- Placeholder source: `{placeholder_source}`.\n"
            f"- Target before repair: `{target}`; function "
            f"{'already exists' if target_before_repair is not None else 'is absent'}; "
            f"primary symbol: `{symbol_state}`.\n"
            f"- Ghidra candidate body before `fixupFunctionBody()`: `{pre_fixup_body}`.\n"
            f"- Conditional target below wrapper: `{backward_target}`.\n"
            f"- Interleaved target-body instruction: `{secondary_target}`.\n"
            f"- Ghidra `fixupFunctionBody()` result: `{repaired}`.\n"
            f"- Wrapper after repair: thunk `{wrapper_after.isThunk()}`; body `{wrapper_body}`.\n"
            f"- Target function body after repair: `{target_body}`.\n"
            f"- Interleaved branch destination: `{secondary_target}`; function before repair `{secondary_function_before}`; "
            f"function after repair `{secondary_function_after}`; target body contains it "
            f"`{target_after.getBody().contains(secondary_target) if target_after and secondary_target else False}`; "
            f"primary symbol before/after `{secondary_symbol_before}` / `{secondary_symbol_after}`.\n"
            f"- Target flow-body candidate before repair: `{target_candidate_body_before}`; it contains the "
            f"interleaved branch destination `{target_candidate_body_before.contains(secondary_target) if secondary_target else False}`.\n"
            f"- The target function was {'precreated for the ordering probe' if require_interleaved_target_ownership else 'created during wrapper repair' if target_before_repair is None else 'present before wrapper repair'}.\n"
        )
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)

def verify_interleaved_thunk_analysis_profile(input_path: Path, enable_aif: bool) -> str:
    """Run a small matched Ghidra analyzer profile to identify when interleaved thunks become function entries.

    @param input_path PE fixture whose target has a conditional edge to a second jump entry.
    @param enable_aif Whether Aggressive Instruction Finder should be included in the selected profile.
    @return Markdown evidence with the final wrapper, target, and secondary-entry bodies.
    @raises RuntimeError if the required analysis options or fixture symbols are unavailable.
    @sideeffects Creates and removes a temporary Ghidra project and runs auto-analysis on the small fixture.
    """
    from ghidra.base.project import GhidraProject
    from ghidra.framework.options import OptionType

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_interleaved_profile_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "interleaved_profile", False)
        program = import_and_reopen(project, input_path)
        options = project.getAnalysisOptions(program)
        required = {
            "Disassemble Entry Points",
            "Function Start Search",
            "Shared Return Calls",
            "Subroutine References",
        }
        optional = {
            "Function Start Search In Functions",
            "Function Start Search After Code",
            "Function Start Search After Data",
        }
        if enable_aif:
            optional.add("Aggressive Instruction Finder")
        available = set()
        for name in options.getOptionNames():
            if "." not in str(name) and options.getType(name) == OptionType.BOOLEAN_TYPE:
                available.add(str(name))
        missing = sorted(required - available)
        if missing:
            raise RuntimeError(f"Ghidra did not expose requested analyzer switches: {missing}")
        selected = required | (optional & available)
        for name in available:
            options.setBoolean(name, name in selected)
        options.getOptions("Subroutine References").setBoolean("Create Thunks Early", True)
        options.getOptions("Shared Return Calls").setBoolean("Assume Contiguous Functions Only", True)
        enabled = sorted(name for name in selected if options.getBoolean(name, False))
        print(f"[interleaved-profile] selected={enabled}", flush=True)

        project.analyze(program)
        symbols = program.getSymbolTable()
        wrapper_symbols = symbols.getSymbols("shared_return_thunk_interleaved_wrapper")
        if not wrapper_symbols.hasNext():
            raise RuntimeError("Interleaved-thunk wrapper export is missing after auto-analysis")
        wrapper_entry = wrapper_symbols.next().getAddress()
        listing = program.getListing()
        wrapper_instruction = listing.getInstructionAt(wrapper_entry)
        if wrapper_instruction is None:
            raise RuntimeError(f"Interleaved-thunk wrapper was not disassembled: {wrapper_entry}")
        target = next(
            (
                reference.getToAddress()
                for reference in wrapper_instruction.getReferencesFrom()
                if reference.getReferenceType().isUnConditional() and reference.getReferenceType().isJump()
            ),
            None,
        )
        if target is None:
            raise RuntimeError(f"Interleaved-thunk wrapper has no unconditional jump: {wrapper_entry}")
        secondary = wrapper_entry.add(wrapper_instruction.getLength())
        function_manager = program.getFunctionManager()
        wrapper = function_manager.getFunctionAt(wrapper_entry)
        target_function = function_manager.getFunctionAt(target)
        secondary_function = function_manager.getFunctionAt(secondary)
        secondary_owner = function_manager.getFunctionContaining(secondary)
        caller_symbols = symbols.getSymbols("shared_return_thunk_interleaved_caller")
        if not caller_symbols.hasNext():
            raise RuntimeError("Interleaved-thunk caller export is missing after auto-analysis")
        caller_entry = caller_symbols.next().getAddress()
        caller_jump = caller_entry.add(1)
        caller_instruction = listing.getInstructionAt(caller_jump)
        caller_reference = next(
            (
                reference
                for reference in caller_instruction.getReferencesFrom()
                if reference.getToAddress() == secondary
            ),
            None,
        ) if caller_instruction is not None else None
        if secondary_function is None:
            raise RuntimeError(
                f"Shared Return Calls did not create the interleaved entry from the successor callback: {secondary}"
            )
        if caller_reference is None or not caller_reference.getReferenceType().isCall():
            raise RuntimeError(
                f"Shared Return Calls did not convert the caller jump after creating the target: "
                f"source={caller_jump}; reference={caller_reference}"
            )
        state = (
            f"AIF={'on' if enable_aif else 'off'}; wrapper={wrapper_entry} body={wrapper.getBody() if wrapper else None}; "
            f"target={target} body={target_function.getBody() if target_function else None}; "
            f"secondary={secondary} function={secondary_function is not None}; "
            f"secondary_owner={secondary_owner.getEntryPoint() if secondary_owner else None}; "
            f"caller={caller_entry}; caller_flow={caller_instruction.getFlowType() if caller_instruction else None}; "
            f"caller_reference={caller_reference.getReferenceType() if caller_reference else None}"
        )
        print(f"[interleaved-profile] {state}", flush=True)
        return (
            f"## Auto-analysis profile with Aggressive Instruction Finder {'enabled' if enable_aif else 'disabled'}\n\n"
            f"- Enabled analyzers: `{', '.join(enabled)}`.\n"
            f"- Wrapper: `{wrapper_entry}`; thunk `{wrapper.isThunk() if wrapper else False}`; "
            f"body `{wrapper.getBody() if wrapper else None}`.\n"
            f"- Direct target: `{target}`; function body `{target_function.getBody() if target_function else 'absent'}`.\n"
            f"- Interleaved entry: `{secondary}`; function present `{secondary_function is not None}`; "
            f"body owner `{secondary_owner.getEntryPoint() if secondary_owner else 'none'}`.\n"
            f"- Later caller: `{caller_entry}`; tail-jump flow `{caller_instruction.getFlowType() if caller_instruction else 'missing'}`; "
            f"reference type `{caller_reference.getReferenceType() if caller_reference else 'missing'}`.\n"
        )
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)

def verify_function_callback_batching_scope(input_path: Path) -> str:
    """Compare Java outcomes when a new boundary is included in a merged or later function callback.

    @param input_path Callback-batching PE fixture with a backward jump into an owner's disjoint body range.
    @return Markdown evidence for the Java split and merged function-callback outcomes.
    @raises RuntimeError if Ghidra's function/body state does not match either staged callback sequence.
    @sideeffects Creates two temporary Ghidra projects, seeds fixture functions and a disjoint body, invokes the real
        Shared Return Java analyzers directly, and drains queued function-creation work after each staged callback.
    """
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.app.plugin.core.function import SharedReturnAnalyzer, SharedReturnJumpAnalyzer
    from ghidra.app.util.importer import MessageLog
    from ghidra.framework.options import OptionType
    from ghidra.program.model.address import AddressSet
    from ghidra.util.task import TaskMonitor
    from ghidra.base.project import GhidraProject

    def run_sequence(sequence_name: str, merged: bool) -> tuple[bool, bool, str]:
        """Run one callback history in a fresh program so earlier function edits cannot leak between cases.

        @param sequence_name Temporary project name suffix used to keep the two Java state histories isolated.
        @param merged Whether the later function callback contains both the new boundary and its successor.
        @return Whether the new boundary and owned target exist after all queued Java work drains, plus its body text.
        @raises RuntimeError if a fixture symbol, seed, or Java callback cannot be applied.
        @sideeffects Imports and closes one Ghidra program and commits function/body changes in that program.
        """
        project_parent = Path(tempfile.mkdtemp(prefix=f"ghidra_shared_return_{sequence_name}_"))
        project = None
        program = None
        try:
            project = GhidraProject.createProject(str(project_parent), sequence_name, False)
            program = import_and_reopen(project, input_path)
            prepare_disassembly(program)
            symbol_table = program.getSymbolTable()

            def symbol_address(name: str):
                """Resolve an exported fixture label and fail before testing if import stripped it.

                @param name Exported symbol name expected in the imported PE.
                @return Imported Ghidra address for that label.
                @raises RuntimeError if the PE loader did not retain the exported name.
                """
                symbols = symbol_table.getSymbols(name)
                if not symbols.hasNext():
                    raise RuntimeError(f"Callback-batching fixture symbol was not imported: {name}")
                return symbols.next().getAddress()

            addresses = {
                name: symbol_address(name)
                for name in (
                    "shared_return_callback_previous",
                    "shared_return_callback_first_boundary",
                    "shared_return_callback_first_jump",
                    "shared_return_callback_owner",
                    "shared_return_callback_owned_target",
                    "shared_return_callback_new_boundary",
                    "shared_return_callback_late_jump",
                    "shared_return_callback_instruction_trigger",
                    "shared_return_callback_next_boundary",
                )
            }
            options = project.getAnalysisOptions(program)
            for option_name in list(options.getOptionNames()):
                # The probe calls the two Java analyzers directly; disabling queued boolean analyzers prevents their
                # unrelated callbacks from changing the staged function-boundary history between assertions.
                if options.getType(option_name) == OptionType.BOOLEAN_TYPE:
                    options.setBoolean(option_name, False)
            shared_return_options = [
                (option_name, options.getBoolean(option_name, False))
                for option_name in options.getOptionNames()
                if "shared return" in str(option_name).lower()
            ]
            print(f"[callback-batching:{sequence_name}] Shared Return options after disable={shared_return_options}", flush=True)

            function_manager = program.getFunctionManager()
            for name in (
                "shared_return_callback_previous",
                "shared_return_callback_first_boundary",
                "shared_return_callback_owner",
                "shared_return_callback_next_boundary",
            ):
                entry = addresses[name]
                if function_manager.getFunctionAt(entry) is None and not CreateFunctionCmd(entry).applyTo(program):
                    raise RuntimeError(f"Unable to seed callback-batching function {name} at {entry}")

            owner = function_manager.getFunctionAt(addresses["shared_return_callback_owner"])
            owner_jump = program.getListing().getInstructionAt(addresses["shared_return_callback_owner"])
            target_instruction = program.getListing().getInstructionAt(addresses["shared_return_callback_owned_target"])
            if owner is None or owner_jump is None or target_instruction is None:
                raise RuntimeError("Callback-batching fixture did not decode its owner and disjoint target instructions")
            if function_manager.getFunctionAt(addresses["shared_return_callback_owned_target"]) is not None:
                raise RuntimeError("The owner target became an exact function before the staged callback test")

            owner_body = AddressSet()
            owner_body.add(addresses["shared_return_callback_owner"], owner_jump.getMaxAddress())
            owner_body.add(
                addresses["shared_return_callback_owned_target"], target_instruction.getMaxAddress()
            )
            transaction = program.startTransaction("Seed callback-batching disjoint owner body")
            committed = False
            try:
                owner.setBody(owner_body)
                committed = True
            finally:
                program.endTransaction(transaction, committed)

            if not owner.getBody().contains(addresses["shared_return_callback_owned_target"]):
                raise RuntimeError("Ghidra did not retain the target inside the owner's disjoint body range")
            if owner.getBody().getNumAddressRanges() < 2:
                raise RuntimeError(f"Expected a disjoint owner body, got {owner.getBody()}")

            function_analyzer = SharedReturnAnalyzer()
            instruction_analyzer = SharedReturnJumpAnalyzer()

            def print_function_scan_scope(entry) -> None:
                """Reconstruct the Java checkAbove/checkBelow interval for the isolated function callback.

                @param entry Function entry whose command scope is being investigated.
                @return No direct value; one concise trace record reports boundary and body filtering facts.
                @sideeffects Writes the reconstructed address-set evidence to stdout for the fixture log.
                """
                listing = program.getListing()
                function = function_manager.getFunctionAt(entry)
                if function is None:
                    raise RuntimeError(f"Cannot reconstruct Shared Return scope for missing function {entry}")
                address_space = entry.getAddressSpace()
                before_functions = listing.getFunctions(
                    AddressSet(address_space.getMinAddress(), entry.subtract(1)), False
                )
                previous = before_functions.next() if before_functions.hasNext() else None
                after_functions = listing.getFunctions(
                    AddressSet(entry.add(1), address_space.getMaxAddress()), True
                )
                following = after_functions.next() if after_functions.hasNext() else None
                body = function.getBody()
                scan = AddressSet()
                scan.addRange(
                    previous.getEntryPoint() if previous is not None else address_space.getMinAddress(), entry
                )
                scan.addRange(
                    entry,
                    following.getEntryPoint().subtract(1) if following is not None else address_space.getMaxAddress(),
                )
                if body.getNumAddressRanges() <= 1:
                    scan.delete(body)
                late_source = addresses["shared_return_callback_late_jump"]
                print(
                    f"[callback-batching:{sequence_name}] reconstructed_scope entry={entry}; "
                    f"previous={previous.getEntryPoint() if previous is not None else None}; "
                    f"next={following.getEntryPoint() if following is not None else None}; "
                    f"body_ranges={body.getNumAddressRanges()}; body={body}; "
                    f"late_source_in_scan={scan.contains(late_source)}; scan={scan}",
                    flush=True,
                )

            def constrain_new_boundary_body() -> None:
                """Match the native fixture's one-range new-function body before callback-order comparisons.

                @return No direct value; the new function retains its code through the later backward-jump source.
                @raises RuntimeError if Ghidra cannot represent the intended one-range body after it is committed.
                @sideeffects Replaces the new boundary body in one transaction and drains queued unrelated work.
                @remarks CreateFunctionCmd can add the already-owned backward target as another body range. The
                    native unit fixture intentionally excludes that range, so this setup keeps callback order as the
                    only variable under comparison.
                """
                entry = addresses["shared_return_callback_new_boundary"]
                function = function_manager.getFunctionAt(entry)
                jump_source = addresses["shared_return_callback_late_jump"]
                jump_instruction = program.getListing().getInstructionAt(jump_source)
                if function is None or jump_instruction is None:
                    raise RuntimeError("The new boundary and its backward jump must exist before body normalization")
                single_range_body = AddressSet()
                single_range_body.add(entry, jump_instruction.getMaxAddress())
                transaction_id = program.startTransaction("Normalize callback-batching new-boundary body")
                committed_body = False
                try:
                    function.setBody(single_range_body)
                    committed_body = True
                finally:
                    program.endTransaction(transaction_id, committed_body)
                project.analyze(program)
                if function.getBody().getNumAddressRanges() != 1:
                    raise RuntimeError(f"New boundary did not retain one normalized body range: {function.getBody()}")
                if not function.getBody().contains(jump_source):
                    raise RuntimeError("Normalized new-boundary body no longer contains the late jump source")
                print(
                    f"[callback-batching:{sequence_name}] normalized new-boundary body={function.getBody()}; "
                    f"late_source_retained={function.getBody().contains(jump_source)}",
                    flush=True,
                )

            def invoke(analyzer, label: str, entries, drain: bool) -> None:
                """Invoke one real Java analyzer callback over exact exported addresses.

                @param analyzer Java Shared Return analyzer instance whose `added()` method is called.
                @param label Transaction label used to make callback stages easy to identify in Ghidra state.
                @param entries Function or instruction addresses supplied in this callback's AddressSet.
                @param drain Whether to let Ghidra process queued function-creation commands before returning.
                @raises RuntimeError if the analyzer refuses its callback.
                @sideeffects Commits callback edits and optionally drains the program analysis queue.
                """
                callback_scope = AddressSet()
                for entry in entries:
                    callback_scope.add(entry, entry)
                if label == "Run isolated new-boundary callback":
                    print_function_scan_scope(entries[0])
                transaction_id = program.startTransaction(label)
                committed_callback = False
                try:
                    if not analyzer.added(program, callback_scope, TaskMonitor.DUMMY, MessageLog()):
                        raise RuntimeError(f"Ghidra rejected callback stage: {label}")
                    immediate_target = function_manager.getFunctionAt(
                        addresses["shared_return_callback_owned_target"]
                    )
                    print(
                        f"[callback-batching:{sequence_name}] stage={label}; "
                        f"target_immediately_after_added={immediate_target}",
                        flush=True,
                    )
                    committed_callback = True
                finally:
                    program.endTransaction(transaction_id, committed_callback)
                if drain:
                    project.analyze(program)
                target_function = function_manager.getFunctionAt(addresses["shared_return_callback_owned_target"])
                new_boundary_function = function_manager.getFunctionAt(addresses["shared_return_callback_new_boundary"])
                print(
                    f"[callback-batching:{sequence_name}] stage={label}; "
                    f"new_boundary={new_boundary_function is not None}; "
                    f"owner_target={target_function is not None}; "
                    f"target_owner={function_manager.getFunctionContaining(addresses['shared_return_callback_owned_target'])}",
                    flush=True,
                )

            if merged:
                # First callback creates the candidate boundary; queued work is drained before the later merged set.
                invoke(function_analyzer, "Discover new callback boundary", [addresses["shared_return_callback_first_boundary"]], True)
                if function_manager.getFunctionAt(addresses["shared_return_callback_new_boundary"]) is None:
                    raise RuntimeError("The first Java callback did not create the exported new boundary")
                constrain_new_boundary_body()
                invoke(
                    function_analyzer,
                    "Run merged new-boundary and successor callback",
                    [addresses["shared_return_callback_new_boundary"], addresses["shared_return_callback_next_boundary"]],
                    False,
                )
                invoke(
                    instruction_analyzer,
                    "Run matching instruction trigger callback",
                    [addresses["shared_return_callback_instruction_trigger"]],
                    False,
                )
                project.analyze(program)
            else:
                # The successor is processed before the new boundary exists; its old previous-function edge must not
                # promote the jump target that is already owned by the earlier function body.
                invoke(
                    function_analyzer,
                    "Run successor callback before new boundary",
                    [addresses["shared_return_callback_next_boundary"]],
                    False,
                )
                invoke(
                    instruction_analyzer,
                    "Run instruction trigger before new boundary",
                    [addresses["shared_return_callback_instruction_trigger"]],
                    True,
                )
                if function_manager.getFunctionAt(addresses["shared_return_callback_owned_target"]) is not None:
                    raise RuntimeError("An early split Java callback created the owner target unexpectedly")
                invoke(
                    function_analyzer,
                    "Discover new callback boundary after successor",
                    [addresses["shared_return_callback_first_boundary"]],
                    True,
                )
                if function_manager.getFunctionAt(addresses["shared_return_callback_new_boundary"]) is None:
                    raise RuntimeError("The later Java callback did not create the exported new boundary")
                constrain_new_boundary_body()
                invoke(
                    function_analyzer,
                    "Run isolated new-boundary callback",
                    [addresses["shared_return_callback_new_boundary"]],
                    True,
                )

            new_boundary_function = function_manager.getFunctionAt(addresses["shared_return_callback_new_boundary"])
            target_function = function_manager.getFunctionAt(addresses["shared_return_callback_owned_target"])
            body_text = str(new_boundary_function.getBody()) if new_boundary_function is not None else "absent"
            print(
                f"[callback-batching:{sequence_name}] new_boundary={new_boundary_function is not None}; "
                f"owner_target={target_function is not None}; body={body_text}",
                flush=True,
            )
            return new_boundary_function is not None, target_function is not None, body_text
        finally:
            if project is not None and program is not None:
                project.close(program)
            shutil.rmtree(project_parent, ignore_errors=True)

    split_boundary, split_target, split_body = run_sequence("callback_split", False)
    merged_boundary, merged_target, merged_body = run_sequence("callback_merged", True)
    if not split_boundary or not merged_boundary:
        raise RuntimeError("The Java callback fixture failed to materialize its exported new boundary")
    native_model_matches_java = not split_target and merged_target
    if not native_model_matches_java:
        raise RuntimeError(
            "The Java split/merged function-callback results no longer match the native callback-batching regression: "
            f"split_target={split_target}, merged_target={merged_target}"
        )
    return (
        "## Function Callback Batching and New Boundary\n\n"
        f"- Split callbacks: new boundary exists `{split_boundary}`; owner target becomes a function `{split_target}`; "
        f"new-boundary body: `{split_body}`.\n"
        f"- Merged function callback: new boundary exists `{merged_boundary}`; owner target becomes a function "
        f"`{merged_target}`; new-boundary body: `{merged_body}`.\n"
        f"- The current native unit-test expectation matches the Java split/merged outcomes: `{native_model_matches_java}`.\n"
        "- The fixture normalizes the new boundary to one body range after Ghidra initially follows the backward edge "
        "into the owner's disjoint range. This keeps the callback-batching contract independent of body expansion.\n"
        "- Passing this fixture establishes the targeted Java split/merged behavior; it does not by itself prove which "
        "production GTA5 callback sequence caused the mismatch.\n"
    )


def verify_late_incoming_reference_callback_visibility(input_path: Path) -> str:
    """Prove a callback cannot apply CALL_RETURN to a computed edge added after its command finishes.

    @param input_path PE fixture with an early jump to a known function and a decoded indirect-jump source.
    @return Markdown evidence that the early edge is converted while the later-added edge stays untouched.
    @raises RuntimeError if the fixture symbols, callback result, or late-reference state differ from the contract.
    @sideeffects Creates and removes a temporary Ghidra project, invokes the Java instruction analyzer, and adds one
        computed reference after that callback's analysis command has drained.
    """
    from ghidra.app.plugin.core.function import SharedReturnJumpAnalyzer
    from ghidra.app.util.importer import MessageLog
    from ghidra.framework.options import OptionType
    from ghidra.program.model.address import AddressSet
    from ghidra.program.model.listing import FlowOverride
    from ghidra.program.model.symbol import RefType, SourceType
    from ghidra.util.task import TaskMonitor

    from ghidra.base.project import GhidraProject

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_late_reference_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "late_reference", False)
        program = import_and_reopen(project, input_path)
        prepare_disassembly(program)
        seeded = seed_destination_functions(program)
        trigger_source = seeded["shared_return_instruction_trigger"]
        selected_target = seeded["shared_return_gap_jump_boundary"]
        late_source = seeded["shared_return_late_reference_source"]
        function_manager = program.getFunctionManager()
        listing = program.getListing()
        reference_manager = program.getReferenceManager()
        trigger_instruction = listing.getInstructionAt(trigger_source)
        late_instruction = listing.getInstructionAt(late_source)
        if trigger_instruction is None or late_instruction is None:
            raise RuntimeError("The callback trigger and late computed-jump instruction must both be decoded")
        if function_manager.getFunctionAt(selected_target) is None:
            raise RuntimeError(f"The selected jump destination is not a seeded function: {selected_target}")
        if any(reference.getReferenceType().isFlow() for reference in reference_manager.getReferencesFrom(late_source)):
            raise RuntimeError(f"The late indirect jump unexpectedly has a flow reference before staging: {late_source}")

        options = project.getAnalysisOptions(program)
        for option_name in list(options.getOptionNames()):
            if options.getType(option_name) == OptionType.BOOLEAN_TYPE:
                options.setBoolean(option_name, False)

        analyzer = SharedReturnJumpAnalyzer()
        callback_scope = AddressSet(trigger_source, trigger_source)
        transaction = program.startTransaction("Run selected-target callback before late reference publication")
        committed = False
        try:
            if not analyzer.added(program, callback_scope, TaskMonitor.DUMMY, MessageLog()):
                raise RuntimeError("Ghidra rejected the selected-target callback")
            committed = True
        finally:
            program.endTransaction(transaction, committed)
        project.analyze(program)
        if trigger_instruction.getFlowOverride() != FlowOverride.CALL_RETURN:
            raise RuntimeError("The early selected-target edge was not converted to CALL_RETURN")

        # Reference analysis publishes this edge only after the earlier callback's ReferenceManager query has ended.
        transaction = program.startTransaction("Publish late computed jump reference")
        committed = False
        try:
            reference_manager.addMemoryReference(
                late_source, selected_target, RefType.COMPUTED_JUMP, SourceType.ANALYSIS, 0
            )
            committed = True
        finally:
            program.endTransaction(transaction, committed)
        if not any(
            reference.getReferenceType().isJump()
            and reference.getToAddress().equals(selected_target)
            for reference in reference_manager.getFlowReferencesFrom(late_source)
        ):
            raise RuntimeError("The staged computed jump was not visible after publication")
        if late_instruction.getFlowOverride() != FlowOverride.NONE:
            raise RuntimeError("The earlier callback consumed a computed jump that did not yet exist")

        print(
            f"[fixture] early callback converted 0x{int(trigger_source.getOffset()):016X}; "
            f"late edge from 0x{int(late_source.getOffset()):016X} stayed NONE",
            flush=True,
        )
        return (
            "## Late Incoming Reference Callback Visibility\n\n"
            f"- Early callback source: `0x{int(trigger_source.getOffset()):016X}`; its selected function was "
            f"`0x{int(selected_target.getOffset()):016X}`.\n"
            f"- Decoded indirect-jump source: `0x{int(late_source.getOffset()):016X}`.\n"
            "- The early callback converted its existing jump to `CALL_RETURN` and its command queue drained.\n"
            "- A computed jump reference from the second source was added only after that callback.\n"
            "- The second source remained `NONE`, proving the earlier command did not consume the later edge.\n"
        )
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)


def verify_late_reference_does_not_select_old_code_callback(input_path: Path) -> str:
    """Prove a late computed edge cannot retroactively widen a completed instruction callback.

    @param input_path PE fixture with an indirect-jump source and an independent unowned gap target.
    @return Markdown evidence that the old callback and later reference-only change leave the gap target absent.
    @raises RuntimeError if the selected function, candidate target, callback result, or late edge differs from the
        fixture contract.
    @sideeffects Creates and removes an isolated Ghidra project, invokes one Java instruction callback before adding a
        computed jump reference, and drains only queued work while automatic analyzers are disabled.
    """
    from ghidra.app.plugin.core.function import SharedReturnJumpAnalyzer
    from ghidra.app.util.importer import MessageLog
    from ghidra.framework.options import OptionType
    from ghidra.program.model.address import AddressSet
    from ghidra.program.model.symbol import RefType, SourceType
    from ghidra.util.task import TaskMonitor

    from ghidra.base.project import GhidraProject

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_stale_callback_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "stale_callback", False)
        program = import_and_reopen(project, input_path)
        prepare_disassembly(program)
        seeded = seed_destination_functions(program)
        selected_entry = seeded["shared_return_gap_jump_boundary"]
        late_source = seeded["shared_return_late_reference_source"]
        candidate_source = seeded["shared_return_gap_jump_source"]
        candidate_target = jump_target_for_function(program, candidate_source)
        function_manager = program.getFunctionManager()
        reference_manager = program.getReferenceManager()
        late_instruction = program.getListing().getInstructionAt(late_source)
        if late_instruction is None:
            raise RuntimeError(f"Late computed-jump source was not decoded: {late_source}")
        if function_manager.getFunctionAt(selected_entry) is None:
            raise RuntimeError(f"Late computed-jump destination is not an existing function: {selected_entry}")
        if function_manager.getFunctionAt(candidate_target) is not None:
            raise RuntimeError(f"The independent gap target was seeded before the callback: {candidate_target}")
        if any(reference.getReferenceType().isFlow() for reference in reference_manager.getReferencesFrom(late_source)):
            raise RuntimeError(f"The late source already has a flow reference: {late_source}")

        options = project.getAnalysisOptions(program)
        for option_name in list(options.getOptionNames()):
            if options.getType(option_name) == OptionType.BOOLEAN_TYPE:
                options.setBoolean(option_name, False)

        analyzer = SharedReturnJumpAnalyzer()
        callback_scope = AddressSet(late_source, late_source)
        transaction = program.startTransaction("Run old instruction callback before publishing its jump edge")
        committed = False
        try:
            if not analyzer.added(program, callback_scope, TaskMonitor.DUMMY, MessageLog()):
                raise RuntimeError("Ghidra rejected the late-source instruction callback")
            committed = True
        finally:
            program.endTransaction(transaction, committed)
        project.analyze(program)
        if function_manager.getFunctionAt(candidate_target) is not None:
            raise RuntimeError(
                f"The callback without a visible jump edge unexpectedly created {candidate_target}"
            )

        # The reference arrives after the old callback, and Reference-only changes do not reschedule this analyzer.
        transaction = program.startTransaction("Publish computed jump after the old instruction callback")
        committed = False
        try:
            reference_manager.addMemoryReference(
                late_source, selected_entry, RefType.COMPUTED_JUMP, SourceType.ANALYSIS, 0
            )
            committed = True
        finally:
            program.endTransaction(transaction, committed)
        if not any(
            reference.getReferenceType().isJump()
            and reference.getToAddress().equals(selected_entry)
            for reference in reference_manager.getFlowReferencesFrom(late_source)
        ):
            raise RuntimeError("The late computed jump was not published in Ghidra's ReferenceManager")
        project.analyze(program)
        if function_manager.getFunctionAt(candidate_target) is not None:
            raise RuntimeError(
                f"A reference-only change retroactively widened the old callback and created {candidate_target}"
            )

        print(
            f"[fixture] old callback source=0x{int(late_source.getOffset()):016X}; "
            f"late target=0x{int(selected_entry.getOffset()):016X}; "
            f"neighbor candidate=0x{int(candidate_target.getOffset()):016X} stayed absent",
            flush=True,
        )
        return (
            "## Late Reference Cannot Widen an Old Instruction Callback\n\n"
            f"- Callback source: `0x{int(late_source.getOffset()):016X}`; no flow reference existed during its Java callback.\n"
            f"- Existing function reached by the late computed edge: `0x{int(selected_entry.getOffset()):016X}`.\n"
            f"- Neighboring unowned jump destination: `0x{int(candidate_target.getOffset()):016X}`.\n"
            "- The candidate stayed absent after the callback completed and after the computed edge was added.\n"
            "- The fixture keeps all automatic boolean analyzers disabled while draining queued work, so only the\n"
            "  explicitly submitted Java callback and its commands can change the candidate.\n"
        )
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)


def configure_analysis(project, program) -> list[str]:
    """Enable Shared Return Calls with its Java-default contiguous-function heuristic."""
    from ghidra.framework.options import OptionType

    options = project.getAnalysisOptions(program)
    for name in list(options.getOptionNames()):
        if options.getType(name) == OptionType.BOOLEAN_TYPE:
            options.setBoolean(name, False)
    options.setBoolean(ANALYZER_NAME, True)
    options.setBoolean(CONTIGUOUS_OPTION, True)
    return sorted(
        str(name)
        for name in options.getOptionNames()
        if options.getType(name) == OptionType.BOOLEAN_TYPE and options.getBoolean(name, False)
    )


def iter_references(iterator):
    """Yield Java references while preserving the typed iterator's lazy traversal.

    @param iterator Ghidra iterator that exposes hasNext/next rather than Python iteration.
    @return Each reference in original manager order; the source iterator is consumed once.
    """
    while iterator.hasNext():
        yield iterator.next()


def run_cached_boundary_history_case(project, input_path: Path) -> list[str]:
    """Check that Java filters a conditional-sibling destination before updating its boundary cache.

    @param project Ghidra project that owns the isolated analyzer fixture program.
    @param input_path PE fixture whose exported previous, owner, and next functions bound the test scan.
    @return Markdown lines documenting the conditional seed, intervening forward jump, and final target outcome.
    @raises RuntimeError when the fixture's expected control-flow shape or Ghidra outcome is absent.
    @sideeffects Imports and analyzes a temporary PE program, then closes it before returning.
    """
    from ghidra.app.cmd.analysis import SharedReturnAnalysisCmd
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.app.cmd.disassemble import DisassembleCommand
    from ghidra.framework.options import OptionType
    from ghidra.program.model.address import AddressSet
    from ghidra.util.task import TaskMonitor

    program = import_and_reopen(project, input_path)
    try:
        def symbol_address(name: str):
            """Resolve one required exported fixture symbol.

            @param name Exact exported symbol name that identifies one fixture boundary or owner.
            @return Imported Ghidra address object used by the direct command's scan scope.
            @raises RuntimeError when the PE export is missing and the intended fixture would be ambiguous.
            """
            iterator = program.getSymbolTable().getSymbols(name)
            if not iterator.hasNext():
                raise RuntimeError(f"Cache-history fixture symbol was not imported: {name}")
            return iterator.next().getAddress()

        previous_entry = symbol_address("shared_return_cache_previous")
        owner_entry = symbol_address("shared_return_cache_owner")
        next_entry = symbol_address("shared_return_cache_next")
        final_target = symbol_address("shared_return_cache_final_target")
        seed_target = symbol_address("shared_return_cache_seed_target")
        conditional_source = symbol_address("shared_return_cache_conditional_source")
        seed_source = symbol_address("shared_return_cache_seed_source")
        forward_source = symbol_address("shared_return_cache_forward_source")
        later_source = symbol_address("shared_return_cache_later_source")
        terminal_target = symbol_address("shared_return_cache_terminal_target")

        # Disassemble only the fixture's intended code ranges. Sweeping every executable byte also decodes linker
        # padding before final_target, creating a synthetic fallthrough that masks the boundary-cache decision.
        decode_ranges = [
            (previous_entry, previous_entry),
            (owner_entry, owner_entry),
            (next_entry, next_entry),
            (final_target, seed_target.add(1)),
            (conditional_source, seed_source.add(4)),
            (forward_source, next_entry),
            (terminal_target, terminal_target),
        ]
        decode_set = AddressSet()
        for start, end in decode_ranges:
            decode_set.add(start, end)
        listing = program.getListing()
        transaction = program.startTransaction("Decode isolated cache-history fixture ranges")
        committed = False
        try:
            for start, end in decode_ranges:
                listing.clearCodeUnits(start, end, False)
            disassemble = DisassembleCommand(decode_set, decode_set, False)
            disassemble.enableCodeAnalysis(False)
            if not disassemble.applyTo(program):
                raise RuntimeError(f"Unable to disassemble cache-history fixture: {disassemble.getStatusMsg()}")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        function_manager = program.getFunctionManager()
        for entry in (previous_entry, owner_entry, next_entry):
            if function_manager.getFunctionAt(entry) is None and not CreateFunctionCmd(entry).applyTo(program):
                raise RuntimeError(f"Unable to seed cache-history function at {entry}")

        conditional_destinations = set()
        unconditional_destinations = set()
        unconditional_edges = []
        instructions = program.getListing().getInstructions(program.getMemory().getExecuteSet(), True)
        while instructions.hasNext():
            instruction = instructions.next()
            source = instruction.getMinAddress()
            for reference in instruction.getReferencesFrom():
                reference_type = reference.getReferenceType()
                if not reference_type.isFlow() or not reference_type.isJump():
                    continue
                target = reference.getToAddress()
                if reference_type.isConditional():
                    conditional_destinations.add(target)
                else:
                    unconditional_destinations.add(target)
                    unconditional_edges.append((source, target))

        shared_targets = [
            target
            for target in conditional_destinations.intersection(unconditional_destinations)
            if previous_entry.compareTo(target) < 0
            and target.compareTo(owner_entry) < 0
            and function_manager.getFunctionAt(target) is None
        ]
        if len(shared_targets) != 1:
            raise RuntimeError(f"Expected one non-function conditional-sibling target; found {shared_targets}")
        seed_target = shared_targets[0]
        seed_sources = [
            source
            for source, target in unconditional_edges
            if target == seed_target
            and previous_entry.compareTo(source) < 0
            and source.compareTo(owner_entry) < 0
        ]
        final_edges = [
            (source, target)
            for source, target in unconditional_edges
            if owner_entry.compareTo(source) < 0
            and source.compareTo(next_entry) < 0
            and target.compareTo(owner_entry) < 0
            and target != seed_target
        ]
        forward_edges = [
            (source, target)
            for source, target in unconditional_edges
            if owner_entry.compareTo(source) < 0
            and source.compareTo(next_entry) < 0
            and target.compareTo(next_entry) > 0
        ]
        if len(seed_sources) != 1 or len(final_edges) != 1 or len(forward_edges) != 1:
            raise RuntimeError(
                "Unexpected cache-history flow shape: "
                f"seed_sources={seed_sources}, final_edges={final_edges}, forward_edges={forward_edges}"
            )
        final_source, discovered_final_target = final_edges[0]
        forward_source, forward_target = forward_edges[0]

        options = project.getAnalysisOptions(program)
        for name in list(options.getOptionNames()):
            if options.getType(name) == OptionType.BOOLEAN_TYPE:
                options.setBoolean(name, False)
        options.setBoolean(ANALYZER_NAME, True)
        options.setBoolean(CONTIGUOUS_OPTION, True)

        command_scope = AddressSet()
        command_scope.add(owner_entry)
        command_scope.add(next_entry)
        transaction = program.startTransaction("Run cached Shared Return boundary-history fixture")
        committed = False
        try:
            command = SharedReturnAnalysisCmd(command_scope, True, False)
            if not command.applyTo(program, TaskMonitor.DUMMY):
                raise RuntimeError("Ghidra rejected the cache-history Shared Return command")
            committed = True
        finally:
            program.endTransaction(transaction, committed)

        # Draining the deferred analysis manager reveals whether Java actually queued a new function command.
        project.analyze(program)
        if function_manager.getFunctionAt(discovered_final_target) is None:
            raise RuntimeError(
                "Ghidra failed to create the later back-jump target after filtering the conditional sibling"
            )
        if function_manager.getFunctionAt(seed_target) is not None:
            raise RuntimeError("Ghidra unexpectedly created the earlier shared destination")
        if function_manager.getFunctionAt(forward_target) is not None:
            raise RuntimeError("Ghidra unexpectedly created the forward jump's terminal target")

        print(
            "[cache-history] "
            f"previous=0x{int(previous_entry.getOffset()):X}; "
            f"seed=0x{int(seed_sources[0].getOffset()):X}->0x{int(seed_target.getOffset()):X}; "
            f"conditional sibling present; forward=0x{int(forward_source.getOffset()):X}"
            f"->0x{int(forward_target.getOffset()):X}; "
            f"later=0x{int(final_source.getOffset()):X}->0x{int(final_target.getOffset()):X}; "
            "later target function created",
            flush=True,
        )
        return [
            "",
            "## Conditional Destination Filter Before Boundary-Cache Update",
            "",
            f"- Earlier unconditional seed jump: `0x{int(seed_sources[0].getOffset()):016X}` to `0x{int(seed_target.getOffset()):016X}`.",
            "- The seed destination also has a conditional incoming jump; the default Java command skips the unconditional candidate before updating boundary-cache state.",
            f"- Intervening forward jump: `0x{int(forward_source.getOffset()):016X}` to terminal target `0x{int(forward_target.getOffset()):016X}`.",
            f"- Later backward jump: `0x{int(final_source.getOffset()):016X}` to `0x{int(final_target.getOffset()):016X}`.",
            "- After queued analysis drains, the later target has a function because the filtered seed did not move the cached previous boundary to the older entry.",
        ]
    finally:
        project.close(program)


def flow_rows(program):
    """Capture jump targets and flow overrides before/after analysis for comparison."""
    rows = []
    iterator = program.getListing().getInstructions(program.getMemory().getExecuteSet(), True)
    while iterator.hasNext():
        instruction = iterator.next()
        override = str(instruction.getFlowOverride())
        if not instruction.getFlowType().isJump() and "CALL_RETURN" not in override:
            continue
        for reference in instruction.getReferencesFrom():
            if reference.getReferenceType().isJump() or reference.getReferenceType().isCall():
                rows.append(
                    (
                        int(instruction.getMinAddress().getOffset()),
                        int(reference.getToAddress().getOffset()),
                        override,
                    )
                )
    return sorted(rows)


def print_jump_target_materialization(program) -> None:
    """Report whether the target bytes needed by the analyzer were decoded before its scan."""
    address_space = program.getAddressFactory().getDefaultAddressSpace()
    for source, target, _override in flow_rows(program):
        target_address = address_space.getAddress(target)
        block = program.getMemory().getBlock(target_address)
        instruction = program.getListing().getInstructionAt(target_address)
        source_owner = program.getFunctionManager().getFunctionContaining(address_space.getAddress(source))
        block_name = str(block.getName()) if block is not None else "unmapped"
        executable = block is not None and block.isExecute()
        decoded = str(instruction) if instruction is not None else "not decoded"
        fall_from = instruction.getFallFrom() if instruction is not None else None
        owner_body = source_owner.getBody() if source_owner is not None else None
        owner_description = (
            f"owner=0x{int(source_owner.getEntryPoint().getOffset()):016X}; "
            f"owner_ranges={owner_body.getNumAddressRanges()}; owner_contains_target={owner_body.contains(target_address)}"
            if owner_body is not None
            else "owner=none"
        )
        print(
            f"[fixture] jump 0x{source:016X} -> 0x{target:016X}; "
            f"block={block_name}; executable={executable}; decoded={decoded}; fall_from={fall_from}; {owner_description}"
        )


def prepare_backward_body_case(program, owner_entry):
    """Give an exported owner a disjoint body range that contains its earlier JMP destination.

    @param program Ghidra fixture program with the backward-body PE already disassembled.
    @param owner_entry Exported function entry whose instruction stream jumps to an earlier code section.
    @return Address of the earlier decoded JMP target, which must not yet be an exact function entry.
    @raises RuntimeError if the fixture bytes, ownership, or address ordering do not match the intended scenario.
    @sideeffects Replaces the owner body in one program transaction with its local range and the target's code range.
    """
    from ghidra.app.cmd.function import CreateFunctionCmd
    from ghidra.program.model.address import AddressSet

    function_manager = program.getFunctionManager()
    owner_function = function_manager.getFunctionAt(owner_entry)
    if owner_function is None:
        if not CreateFunctionCmd(owner_entry).applyTo(program):
            raise RuntimeError(f"Unable to create backward-body owner at {owner_entry}")
        owner_function = function_manager.getFunctionAt(owner_entry)
    if owner_function is None:
        raise RuntimeError(f"Backward-body owner is still absent at {owner_entry}")

    listing = program.getListing()
    jump_source = owner_entry.add(2)
    jump_instruction = listing.getInstructionAt(jump_source)
    if jump_instruction is None or not jump_instruction.getFlowType().isJump():
        raise RuntimeError(f"Backward-body source JMP was not decoded at {jump_source}")
    target_entry = next(
        (
            reference.getToAddress()
            for reference in jump_instruction.getReferencesFrom()
            if reference.getReferenceType().isJump()
        ),
        None,
    )
    if target_entry is None or target_entry.compareTo(owner_entry) >= 0:
        raise RuntimeError(f"The fixture JMP at {jump_source} does not point to a lower address")
    if function_manager.getFunctionAt(target_entry) is not None:
        raise RuntimeError(f"Backward-body target is already a function entry: {target_entry}")

    first_target_instruction = listing.getInstructionAt(target_entry)
    if first_target_instruction is None:
        raise RuntimeError(f"Backward-body target has no decoded instruction: {target_entry}")
    last_target_instruction = listing.getInstructionAfter(first_target_instruction.getMaxAddress())
    if last_target_instruction is None:
        raise RuntimeError(f"Backward-body target block is incomplete at {target_entry}")

    body = AddressSet()
    body.add(owner_entry, jump_instruction.getMaxAddress())
    body.add(target_entry, last_target_instruction.getMaxAddress())
    transaction = program.startTransaction("Seed disjoint backward-jump owner body")
    committed = False
    try:
        owner_function.setBody(body)
        committed = True
    finally:
        program.endTransaction(transaction, committed)

    if not owner_function.getBody().contains(target_entry) or owner_function.getBody().getNumAddressRanges() < 2:
        raise RuntimeError("The backward-body owner did not retain the earlier target as a disjoint range")
    return target_entry


def print_contiguous_candidate_state(program, selected_entries, source_function_entry) -> None:
    """Show Java scan membership, target decoding, predecessor fallthrough, and target terminal state."""
    from ghidra.program.model.address import AddressSet
    from ghidra.program.model.symbol import RefType, SymbolType

    listing = program.getListing()
    symbol_table = program.getSymbolTable()
    scan_set = AddressSet()
    selected = AddressSet()
    for entry in selected_entries:
        selected.add(entry)
    functions = symbol_table.getSymbols(selected, SymbolType.FUNCTION, True)
    selected_functions = []
    while functions.hasNext():
        selected_functions.append(functions.next().getObject())
    selected_functions.sort(key=lambda function: int(function.getEntryPoint().getOffset()))

    def function_before(address):
        space = address.getAddressSpace()
        if address == space.getMinAddress():
            return None
        interval = AddressSet(space.getMinAddress(), address.subtract(1))
        previous = listing.getFunctions(interval, False)
        return previous.next() if previous.hasNext() else None

    def function_after(address):
        space = address.getAddressSpace()
        if address == space.getMaxAddress():
            return None
        interval = AddressSet(address.add(1), space.getMaxAddress())
        following = listing.getFunctions(interval, True)
        return following.next() if following.hasNext() else None

    for function in selected_functions:
        entry = function.getEntryPoint()
        previous = function_before(entry)
        scan_set.addRange(previous.getEntryPoint() if previous is not None else entry.getAddressSpace().getMinAddress(), entry)
        body = function.getBody()
        if body.getNumAddressRanges() > 1:
            scan_set.add(body)
        following = function_after(entry)
        end = following.getEntryPoint().subtract(1) if following is not None else entry.getAddressSpace().getMaxAddress()
        scan_set.addRange(entry, end)
        if body.getNumAddressRanges() <= 1:
            scan_set.delete(body)

    source_function = program.getFunctionManager().getFunctionAt(source_function_entry)
    source_instructions = listing.getInstructions(source_function.getBody(), True)
    source_address = None
    target_address = None
    while source_instructions.hasNext():
        instruction = source_instructions.next()
        flow_type = instruction.getFlowType()
        if not flow_type.isJump() or flow_type.isConditional():
            continue
        for reference in instruction.getReferencesFrom():
            if reference.getReferenceType().isJump():
                source_address = instruction.getMinAddress()
                target_address = reference.getToAddress()
                break
        if source_address is not None:
            break
    if source_address is None or target_address is None:
        raise RuntimeError("The seeded source body lost its unconditional jump candidate")
    source_instruction = listing.getInstructionAt(source_address)
    target_instruction = listing.getInstructionAt(target_address)
    target_predecessor = listing.getInstructionBefore(target_address)
    predecessor_falls_through = (
        target_predecessor is not None and target_predecessor.getFallThrough() == target_address
    )
    flow_refs = [ref for ref in source_instruction.getReferencesFrom() if ref.getReferenceType().isFlow()]
    target_refs = program.getReferenceManager().getReferencesTo(target_address)
    conditional_incoming = False
    while target_refs.hasNext():
        if target_refs.next().getReferenceType().isConditional():
            conditional_incoming = True
            break
    next_function = function_after(source_address)
    next_entry = int(next_function.getEntryPoint().getOffset()) if next_function is not None else None
    next_entry_text = f"0x{next_entry:016X}" if next_entry is not None else "none"
    print(
        f"[fixture] Java contiguous scan ranges={scan_set.getNumAddressRanges()}; "
        f"source_in_scan_set={scan_set.contains(source_address)}; "
        f"source_flows={len(flow_refs)}; source_flow={flow_refs[0].getReferenceType() if flow_refs else 'none'}; "
        f"next_function={next_entry_text}; "
        f"target_function={program.getFunctionManager().getFunctionAt(target_address)}; "
        f"target_decoded={target_instruction is not None}; "
        f"target_predecessor={target_predecessor}; predecessor_falls_through={predecessor_falls_through}; "
        f"target_conditional_incoming={conditional_incoming}; "
        f"target_is_terminator={target_instruction.getFlowType() == RefType.TERMINATOR if target_instruction else 'n/a'}"
    )


def jump_target_for_function(program, function_entry):
    """Return one unconditional jump target originating in the requested seeded source function.

    @param program Ghidra program containing disassembled fixture code and seeded function bodies.
    @param function_entry Entry address of the seeded source whose unconditional jump is inspected.
    @return Target address referenced by that source's jump instruction.
    @raises RuntimeError when the source no longer has a unique matching jump in the fixture.
    """
    address_space = program.getAddressFactory().getDefaultAddressSpace()
    function = program.getFunctionManager().getFunctionAt(function_entry)
    if function is None:
        raise RuntimeError(f"Missing seeded source function at {function_entry}")
    iterator = program.getListing().getInstructions(function.getBody(), True)
    while iterator.hasNext():
        instruction = iterator.next()
        flow_type = instruction.getFlowType()
        if not flow_type.isJump() or flow_type.isConditional():
            continue
        for reference in instruction.getReferencesFrom():
            if reference.getReferenceType().isJump():
                return reference.getToAddress()
    raise RuntimeError(f"No unconditional jump target found for seeded source {function_entry}")
def function_rows(program):
    """Capture the functions relevant to shared-return target resolution."""
    return sorted(
        (int(function.getEntryPoint().getOffset()), str(function.getName()))
        for function in program.getFunctionManager().getFunctions(True)
        if not function.isExternal()
    )


def keyed_delta(before, after, key_size: int):
    """Return exact added, removed, and changed rows keyed by their stable prefix."""
    before_map = {row[:key_size]: row for row in before}
    after_map = {row[:key_size]: row for row in after}
    added = sorted(after_map[key] for key in set(after_map) - set(before_map))
    removed = sorted(before_map[key] for key in set(before_map) - set(after_map))
    changed = sorted(
        (before_map[key], after_map[key])
        for key in set(before_map) & set(after_map)
        if before_map[key] != after_map[key]
    )
    return added, removed, changed


def render_functions(title: str, rows, provenance: str) -> list[str]:
    """Render one function snapshot with provenance."""
    lines = [f"### {title}", "", "| Entry | Name | Provenance |", "| --- | --- | --- |"]
    lines.extend(f"| `0x{entry:016X}` | `{name}` | {provenance} |" for entry, name in rows)
    if not rows:
        lines.append("| _(none)_ | | |")
    return lines


def render_flows(title: str, rows, provenance: str) -> list[str]:
    """Render one jump-flow snapshot with provenance."""
    lines = [f"### {title}", "", "| Source | Target | Flow override | Provenance |", "| --- | --- | --- | --- |"]
    lines.extend(f"| `0x{source:016X}` | `0x{target:016X}` | `{override}` | {provenance} |" for source, target, override in rows)
    if not rows:
        lines.append("| _(none)_ | | | |")
    return lines


def render(input_path: Path, enabled: list[str], command_scope_names: list[str],
           before_functions, after_functions, before, after, conditional_target_has_incoming_flow: bool,
           target_present_after_direct_command: bool, conditional_target_is_function: bool,
           late_conditional_target: int, late_conditional_target_is_function: bool) -> str:
    """Render post-command state without claiming analyzer provenance the harness cannot prove.

    @param input_path Executable analyzed by the isolated fixture project.
    @param enabled Boolean Ghidra analysis options enabled by the fixture.
    @param command_scope_names Seeded function symbols passed to SharedReturnAnalysisCmd.
    @param before_functions Function inventory captured before the command and queued analysis.
    @param after_functions Function inventory captured after queued project analysis.
    @param before Jump-flow rows captured before the command and queued analysis.
    @param after Jump-flow rows captured after queued project analysis.
    @param conditional_target_has_incoming_flow Whether a conditional flow reaches the shared candidate target.
    @param target_present_after_direct_command Whether the target is visible immediately after `applyTo()` returns.
    @param conditional_target_is_function Whether the conditional candidate exists after all queued analyzers run.
    @param late_conditional_target Address accepted before a conditional flow was added to it.
    @param late_conditional_target_is_function Whether that queued target exists after analysis drains.
    @return Markdown report that distinguishes final state from analyzer-specific attribution.
    """
    function_added, function_removed, function_changed = keyed_delta(before_functions, after_functions, 1)
    flow_added, flow_removed, flow_changed = keyed_delta(before, after, 2)
    lines = [
        "# Shared Return Calls Behavioral Fixture",
        "",
        "> Generated from actual Ghidra function and flow-state snapshots. The two candidate destinations remain unseeded; source bodies and scan boundaries are setup.",
        "",
        "## Input",
        "",
        f"- **Executable:** `{input_path.name}`",
        f"- **Executable bytes:** `{input_path.stat().st_size}`",
        "",
        "## Analysis Configuration",
        "",
        "| Enabled boolean option |",
        "| --- |",
    ]
    lines.extend(f"| `{name}` |" for name in enabled)
    lines.extend(
        [
            "",
            "The fixture executes `SharedReturnAnalysisCmd` with `assumeContiguousFunctions=true` and "
            f"`considerConditionalBranches=false`, scoped to `{', '.join(command_scope_names)}`.",
            "",
            "The command queues function-creation work in Ghidra's analysis manager. The final snapshot is taken after "
            "`project.analyze()` drains queued work, so a function created by another analyzer is not attributed to "
            "Shared Return Calls from final membership alone.",
            "",
            f"- **Conditional incoming flow reaches the contiguous candidate target:** "
            f"`{conditional_target_has_incoming_flow}`.",
            f"- **Target function visible immediately after the direct command:** "
            f"`{target_present_after_direct_command}`. The command queues function work, so this state is recorded "
            "separately from the drained analysis queue.",
            f"- **Target function visible after queued project analysis:** `{conditional_target_is_function}`. "
            "This later inventory state is not assigned to Shared Return Calls without a decision trace.",
            f"- **Target receiving a conditional flow after the direct command:** `0x{late_conditional_target:016X}`.",
            f"- **That previously queued target function visible after analysis drains:** "
            f"`{late_conditional_target_is_function}`.",
            "",
            "## Before target analysis",
        ]
    )
    lines.extend(render_functions("Functions visible before target analysis", before_functions, "Disassembler/fixture prerequisite"))
    lines.extend(render_flows("Jump flow visible before target analysis", before, "Pre-existing flow state"))
    lines.extend(["", "## After target analysis"])
    lines.extend(render_functions("Functions visible after target analysis", after_functions, "Post-target function state"))
    lines.extend(render_flows("Jump flow visible after target analysis", after, "Post-target flow state"))
    lines.extend(["", "## Delta", "", "Seeded destination functions are prerequisites and are classified as pre-existing. The tables show final program-state changes after the command and queued auto-analysis; they do not claim analyzer-specific provenance.", "", "### Function delta", "", "| Change | Entry | Before name | After name |", "| --- | --- | --- | --- |"])
    lines.extend(f"| Added | `0x{entry:016X}` | | `{name}` |" for entry, name in function_added)
    lines.extend(f"| Removed | `0x{entry:016X}` | `{name}` | |" for entry, name in function_removed)
    lines.extend(f"| Changed | `0x{before_entry:016X}` | `{before_name}` | `{after_name}` |" for (before_entry, before_name), (_, after_name) in function_changed)
    if not function_added and not function_removed and not function_changed:
        lines.append("| _(none)_ | | | |")
    lines.extend(["", "### Flow delta", "", "| Change | Source | Target | Before override | After override |", "| --- | --- | --- | --- | --- |"])
    lines.extend(f"| Added | `0x{source:016X}` | `0x{target:016X}` | | `{override}` |" for source, target, override in flow_added)
    lines.extend(f"| Removed | `0x{source:016X}` | `0x{target:016X}` | `{override}` | |" for source, target, override in flow_removed)
    lines.extend(f"| Changed | `0x{source:016X}` | `0x{target:016X}` | `{before_override}` | `{after_override}` |" for (source, target, before_override), (_, _, after_override) in flow_changed)
    if not flow_added and not flow_removed and not flow_changed:
        lines.append("| _(none)_ | | | | |")
    call_return_changes = sum(1 for _, after_row in flow_changed if "CALL_RETURN" in after_row[2])
    lines.extend(["", "### Delta conclusion", "", f"- **Functions added:** `{len(function_added)}`; removed: `{len(function_removed)}`; changed: `{len(function_changed)}`.", f"- **Flow rows added:** `{len(flow_added)}`; removed: `{len(flow_removed)}`; changed: `{len(flow_changed)}`.", f"- **Flow rows changed to `CALL_RETURN`:** `{call_return_changes}`.", ""])
    return "\n".join(lines)


def main() -> int:
    """Run the isolated analyzer and cleanly save and close its temporary project."""
    fixture_dir = Path(__file__).resolve().parent
    input_path = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else fixture_dir / "test_shared_return_calls.exe"
    owned_forward_thunk_only = len(sys.argv) > 2 and sys.argv[2] == "--owned-forward-thunk-only"
    later_owner_thunk_only = len(sys.argv) > 2 and sys.argv[2] == "--later-owner-thunk-only"
    nested_thunk_carve_only = len(sys.argv) > 2 and sys.argv[2] == "--nested-thunk-carve-only"
    output_path = (
        Path(sys.argv[2]).resolve()
        if len(sys.argv) > 2
        and not owned_forward_thunk_only
        and not later_owner_thunk_only
        and not nested_thunk_carve_only
        else fixture_dir / "test_shared_return_calls.md"
    )
    if not input_path.is_file():
        print(f"ERROR: executable does not exist: {input_path}", file=sys.stderr)
        return 2
    import pyghidra

    ghidra_install_dir = os.environ.get("GHIDRA_INSTALL_DIR")
    if not ghidra_install_dir:
        print("ERROR: GHIDRA_INSTALL_DIR must point to the selected Ghidra 12.3 installation.", file=sys.stderr)
        return 2
    selected_install_dir = Path(ghidra_install_dir).resolve()
    launcher = pyghidra.start(install_dir=selected_install_dir)
    print(f"[+] PyGhidra selected installation: {selected_install_dir}", flush=True)
    if launcher is not None and Path(str(launcher.install_dir)).resolve() != selected_install_dir:
        raise RuntimeError(f"PyGhidra selected {launcher.install_dir}, expected {selected_install_dir}")
    if owned_forward_thunk_only:
        try:
            print(verify_owned_forward_thunk_target(input_path))
            return 0
        except Exception as error:
            print(f"ERROR: Owned-forward-thunk fixture failed: {error}", file=sys.stderr)
            return 1
    if later_owner_thunk_only:
        try:
            print(verify_later_owner_target_preserved(input_path))
            return 0
        except Exception as error:
            print(f"ERROR: Later-owner-thunk fixture failed: {error}", file=sys.stderr)
            return 1
    if nested_thunk_carve_only:
        try:
            print(verify_nested_thunk_after_outer_body_carve(input_path))
            return 0
        except Exception as error:
            print(f"ERROR: Nested-thunk-carve fixture failed: {error}", file=sys.stderr)
            return 1
    from ghidra.base.project import GhidraProject

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_calls_"))
    project = None
    try:
        instruction_callback_report = verify_instruction_callback_neighbor_discovery(input_path)
        precommit_callback_report = verify_precommit_instruction_callback_window(input_path)
        callback_batching_report = verify_separate_instruction_callback_scopes(input_path)
        callback_batch_fixture = fixture_dir / "test_shared_return_callback_batch.exe"
        if not callback_batch_fixture.is_file():
            raise RuntimeError(
                f"Callback-batching fixture executable is missing; build it with {fixture_dir / 'build.bat'}"
            )
        function_callback_batching_report = verify_function_callback_batching_scope(callback_batch_fixture)
        forward_body_fixture = fixture_dir / "test_shared_return_forward_body_overlap.exe"
        if not forward_body_fixture.is_file():
            raise RuntimeError(
                f"Forward-body-overlap fixture executable is missing; build it with {fixture_dir / 'build.bat'}"
            )
        forward_body_overlap_report = verify_forward_disjoint_body_overlap(forward_body_fixture)
        owned_forward_thunk_fixture = fixture_dir / "test_shared_return_owned_forward_thunk_target.exe"
        if not owned_forward_thunk_fixture.is_file():
            raise RuntimeError(
                f"Owned-forward-thunk fixture executable is missing; build it with {fixture_dir / 'build.bat'}"
            )
        owned_forward_thunk_report = verify_owned_forward_thunk_target(owned_forward_thunk_fixture)
        later_owner_thunk_report = verify_later_owner_target_preserved(owned_forward_thunk_fixture)
        thunk_placeholder_fixture = fixture_dir / "test_shared_return_thunk_placeholder_repair.exe"
        if not thunk_placeholder_fixture.is_file():
            raise RuntimeError(
                f"Thunk-placeholder fixture executable is missing; build it with {fixture_dir / 'build.bat'}"
            )
        thunk_placeholder_report = verify_thunk_placeholder_body_repair(thunk_placeholder_fixture)
        backward_thunk_placeholder_fixture = fixture_dir / "test_shared_return_thunk_backward_body_repair.exe"
        if not backward_thunk_placeholder_fixture.is_file():
            raise RuntimeError(
                "Backward-thunk-placeholder fixture executable is missing; "
                f"build it with {fixture_dir / 'build.bat'}"
            )
        backward_thunk_placeholder_report = verify_thunk_placeholder_body_repair(
            backward_thunk_placeholder_fixture,
            wrapper_symbol_name="shared_return_thunk_placeholder_backward_wrapper",
            report_heading="Backward Target Flow During Thunk Placeholder Repair",
            require_backward_target_flow=True,
        )
        interleaved_thunk_placeholder_fixture = fixture_dir / "test_shared_return_thunk_interleaved_body.exe"
        if not interleaved_thunk_placeholder_fixture.is_file():
            raise RuntimeError(
                f"Interleaved-thunk-placeholder fixture executable is missing: {interleaved_thunk_placeholder_fixture}"
            )
        interleaved_thunk_placeholder_report = verify_thunk_placeholder_body_repair(
            interleaved_thunk_placeholder_fixture,
            wrapper_symbol_name="shared_return_thunk_interleaved_wrapper",
            report_heading="Interleaved Target Body During Thunk Placeholder Repair",
            require_interleaved_target_ownership=True,
        )
        interleaved_target_discovered_report = verify_thunk_placeholder_body_repair(
            interleaved_thunk_placeholder_fixture,
            wrapper_symbol_name="shared_return_thunk_interleaved_wrapper",
            report_heading="Interleaved Target Created During Placeholder Repair",
        )
        interleaved_default_profile_report = verify_interleaved_thunk_analysis_profile(
            interleaved_thunk_placeholder_fixture, enable_aif=False
        )
        interleaved_aif_profile_report = verify_interleaved_thunk_analysis_profile(
            interleaved_thunk_placeholder_fixture, enable_aif=True
        )
        late_reference_callback_report = verify_late_incoming_reference_callback_visibility(input_path)
        stale_callback_reference_report = verify_late_reference_does_not_select_old_code_callback(input_path)
        project = GhidraProject.createProject(str(project_parent), "shared_return_calls", False)
        program = import_and_reopen(project, input_path)
        print("[fixture] imported PE", flush=True)
        prepare_disassembly(program)
        print("[fixture] disassembled executable blocks", flush=True)
        seeded_functions = seed_destination_functions(program)
        backward_target = prepare_backward_body_case(
            program, seeded_functions["shared_return_backward_body_owner"]
        )
        print("[fixture] seeded functions and cropped source bodies", flush=True)
        verify_shared_return_trigger_contract(program, seeded_functions["shared_return_gap_source"])
        print_jump_target_materialization(program)
        before = flow_rows(program)
        before_functions = function_rows(program)
        enabled = configure_analysis(project, program)
        if enabled != sorted([ANALYZER_NAME, CONTIGUOUS_OPTION]):
            raise RuntimeError(f"Unexpected enabled analysis options: {enabled}")
        # A targeted command address set makes the preceding-source/next-boundary case reproducible; project-wide
        # scheduling alone can narrow analyzer callbacks to different address batches across Ghidra releases.
        from ghidra.app.cmd.analysis import SharedReturnAnalysisCmd
        from ghidra.program.model.address import AddressSet
        from ghidra.util.task import TaskMonitor
        from java.lang import System

        command_scope_names = [
            "shared_return_gap_source",
            "shared_return_gap_jump_source",
            "shared_return_gap_jump_boundary",
            "shared_return_gap_terminal_source",
            "shared_return_gap_boundary",
            "shared_return_target",
            "shared_return_conditional_gap_source",
            "shared_return_conditional_gap_boundary",
            "shared_return_backward_body_owner",
        ]
        command_scope = AddressSet()
        for name in command_scope_names:
            command_scope.add(seeded_functions[name])
        selected_entries = [seeded_functions[name] for name in command_scope_names]
        print_contiguous_candidate_state(program, selected_entries, seeded_functions["shared_return_gap_source"])
        print_contiguous_candidate_state(
            program, selected_entries, seeded_functions["shared_return_gap_jump_source"]
        )
        print_contiguous_candidate_state(
            program, selected_entries, seeded_functions["shared_return_gap_terminal_source"]
        )
        backward_owner = seeded_functions["shared_return_backward_body_owner"]
        if jump_target_for_function(program, backward_owner) != backward_target:
            raise RuntimeError("The backward-body owner jump changed after its disjoint body was seeded")
        backward_owner_function = program.getFunctionManager().getFunctionAt(backward_owner)
        if backward_target.compareTo(backward_owner) >= 0:
            raise RuntimeError(
                f"Backward-body target 0x{int(backward_target.getOffset()):016X} is not before owner "
                f"0x{int(backward_owner.getOffset()):016X}"
            )
        if program.getFunctionManager().getFunctionAt(backward_target) is not None:
            raise RuntimeError("Backward-body target was seeded as a function before Shared Return analysis")
        if backward_owner_function is None or not backward_owner_function.getBody().contains(backward_target):
            raise RuntimeError(
                "The backward-jump fixture must begin with its target claimed by the owner's function body"
            )
        if backward_owner_function.getBody().getNumAddressRanges() < 2:
            raise RuntimeError("The backward-jump owner must have a disjoint body range before Shared Return analysis")
        backward_owner_initial_range_count = backward_owner_function.getBody().getNumAddressRanges()
        print(
            f"[fixture] backward body owner=0x{int(backward_owner.getOffset()):016X}; "
            f"target=0x{int(backward_target.getOffset()):016X}; "
            f"owner_ranges={backward_owner_function.getBody().getNumAddressRanges()}; "
            "target is in owner body and has no exact function"
        )
        print_contiguous_candidate_state(program, selected_entries, backward_owner)
        conditional_candidate_target = jump_target_for_function(
            program, seeded_functions["shared_return_conditional_gap_source"]
        )
        conditional_incoming = program.getReferenceManager().getReferencesTo(conditional_candidate_target)
        has_conditional_incoming = False
        while conditional_incoming.hasNext():
            reference = conditional_incoming.next()
            reference_type = reference.getReferenceType()
            print(
                f"[fixture] target incoming source=0x{int(reference.getFromAddress().getOffset()):016X}; "
                f"type={reference_type}; is_flow={reference_type.isFlow()}; "
                f"is_conditional={reference_type.isConditional()}"
            )
            if reference_type.isConditional():
                has_conditional_incoming = True
        if not has_conditional_incoming:
            raise RuntimeError("The conditional target fixture has no decoded conditional incoming reference")
        if program.getFunctionManager().getFunctionAt(conditional_candidate_target) is not None:
            raise RuntimeError("The conditional target was seeded before Shared Return analysis")
        print(
            f"[fixture] conditional candidate target=0x{int(conditional_candidate_target.getOffset()):016X}; "
            "conditional incoming reference exists; target function is absent before analysis"
        )
        fallthrough_target = jump_target_for_function(program, seeded_functions["shared_return_gap_source"])
        System.setProperty("recode.sharedreturn.trace.owner", f"0x{int(backward_owner.getOffset()):X}")
        System.setProperty(
            "recode.sharedreturn.trace.source",
            f"0x{int(backward_owner.getOffset()) + 2:X}",
        )
        System.setProperty("recode.sharedreturn.trace.target", f"0x{int(backward_target.getOffset()):X}")
        jump_thunk_target = jump_target_for_function(
            program, seeded_functions["shared_return_gap_jump_source"]
        )
        terminal_target = jump_target_for_function(program, seeded_functions["shared_return_gap_terminal_source"])
        jump_thunk_instruction = program.getListing().getInstructionAt(jump_thunk_target)
        if jump_thunk_instruction is None:
            raise RuntimeError("The unconditional-JMP thunk candidate was not decoded before Shared Return analysis")
        from ghidra.program.model.symbol import RefType, SourceType

        if jump_thunk_instruction.getFlowType() == RefType.TERMINATOR:
            raise RuntimeError(
                "The thunk fixture must decode as an unconditional jump, not Ghidra RefType.TERMINATOR"
            )
        if program.getFunctionManager().getFunctionAt(jump_thunk_target) is not None:
            raise RuntimeError("The unconditional-JMP thunk target was seeded before Shared Return analysis")
        print(
            f"[fixture] JMP target 0x{int(jump_thunk_target.getOffset()):016X}; "
            f"Ghidra flow type={jump_thunk_instruction.getFlowType()}; target function absent before analysis"
        )
        transaction = program.startTransaction("Run targeted Shared Return oracle command")
        committed = False
        try:
            print("[fixture] applying SharedReturnAnalysisCmd", flush=True)
            command = SharedReturnAnalysisCmd(command_scope, True, False)
            if not command.applyTo(program, TaskMonitor.DUMMY):
                raise RuntimeError("Ghidra rejected the targeted Shared Return command")
            # The live Function object may change when queued create-function work drains, so capture this state now.
            backward_target_present_after_direct_command = (
                program.getFunctionManager().getFunctionAt(backward_target) is not None
            )
            backward_owner_contains_target_after_direct_command = backward_owner_function.getBody().contains(
                backward_target
            )
            print(
                f"[fixture] backward target immediately after SharedReturnAnalysisCmd="
                f"{backward_target_present_after_direct_command}; "
                f"owner still contains target={backward_owner_contains_target_after_direct_command}"
            )
            # The queued manager is intentionally not drained yet: this snapshot distinguishes a target requested by
            # the command itself from one introduced later by unrelated project analysis.
            target_present_after_direct_command = (
                program.getFunctionManager().getFunctionAt(conditional_candidate_target) is not None
            )
            print(
                f"[fixture] target function immediately after SharedReturnAnalysisCmd="
                f"{target_present_after_direct_command}"
            )
            # Ghidra queues CreateFunctionCmd, so this immediate inventory does not reveal whether the command queued
            # a target; the fixture report keeps this snapshot separate from the drained final inventory.
            if target_present_after_direct_command:
                raise RuntimeError(
                    "The conditional target became visible before the deferred analysis queue was drained"
                )
            # Model the queued-callback race: the command accepted its unconditional target before this flow existed,
            # while CreateFunctionCmd is still waiting for AutoAnalysisManager to drain the deferred command queue.
            late_conditional_source = next(
                reference.getFromAddress()
                for reference in iter_references(
                    program.getReferenceManager().getReferencesTo(conditional_candidate_target)
                )
                if reference.getReferenceType().isConditional()
            )
            program.getReferenceManager().addMemoryReference(
                late_conditional_source,
                jump_thunk_target,
                RefType.CONDITIONAL_JUMP,
                SourceType.ANALYSIS,
                0,
            )
            late_target_has_conditional_incoming = any(
                reference.getReferenceType().isConditional()
                for reference in iter_references(program.getReferenceManager().getReferencesTo(jump_thunk_target))
            )
            if not late_target_has_conditional_incoming:
                raise RuntimeError("The queued-target fixture failed to add its later conditional incoming flow")
            print(
                f"[fixture] added conditional incoming reference to queued target "
                f"0x{int(jump_thunk_target.getOffset()):016X} after the direct command"
            )
            committed = True
        finally:
            program.endTransaction(transaction, committed)
        print("[fixture] command applied; running queued analyzer work", flush=True)
        try:
            project.analyze(program)
        except Exception as error:
            existing_functions = []
            iterator = program.getFunctionManager().getFunctions(True)
            while iterator.hasNext():
                function = iterator.next()
                existing_functions.append(
                    f"0x{int(function.getEntryPoint().getOffset()):016X}:{function.getName()}"
                    f"[{function.getBody().getMinAddress()}-{function.getBody().getMaxAddress()}]"
                )
            raise RuntimeError(f"Queued analysis failed; current functions={existing_functions}") from error
        function_manager = program.getFunctionManager()
        if function_manager.getFunctionAt(fallthrough_target) is not None:
            raise RuntimeError("Ghidra unexpectedly created the target whose predecessor falls through to it")
        if function_manager.getFunctionAt(jump_thunk_target) is None:
            raise RuntimeError("Ghidra failed to create the unseeded unconditional-JMP thunk target")
        backward_target_function = function_manager.getFunctionAt(backward_target)
        if backward_target_function is None:
            raise RuntimeError("Ghidra failed to create the backward JMP target inside the disjoint owner body")
        backward_owner_after = function_manager.getFunctionAt(backward_owner)
        if backward_owner_after is None or backward_owner_after.getBody().contains(backward_target):
            raise RuntimeError("Ghidra did not carve the created backward target out of the previous owner body")
        print(
            f"[fixture] backward target final function=0x{int(backward_target_function.getEntryPoint().getOffset()):016X}; "
            f"owner retains target={backward_owner_after.getBody().contains(backward_target)}"
        )
        late_conditional_target_is_function = function_manager.getFunctionAt(jump_thunk_target) is not None
        if function_manager.getFunctionAt(terminal_target) is not None:
            raise RuntimeError("Ghidra unexpectedly created a terminal target that its Java guard defers")
        conditional_target_is_function = function_manager.getFunctionAt(conditional_candidate_target) is not None
        print(
            f"[fixture] conditional candidate target=0x{int(conditional_candidate_target.getOffset()):016X}; "
            f"final function present after queued work={conditional_target_is_function}; "
            "final presence is not attributed to Shared Return Calls"
        )
        after = flow_rows(program)
        after_functions = function_rows(program)
        project.save(program)
        report_text = render(input_path, enabled, command_scope_names, before_functions, after_functions, before, after,
                             has_conditional_incoming, target_present_after_direct_command, conditional_target_is_function,
                             int(jump_thunk_target.getOffset()), late_conditional_target_is_function)
        report_text += (
            "\n## Backward JMP Into a Disjoint Owner Body\n\n"
            f"- Owner entry: `0x{int(backward_owner.getOffset()):016X}`.\n"
            f"- Backward jump target: `0x{int(backward_target.getOffset()):016X}`.\n"
            f"- Before Shared Return, the target belonged to one of the owner's "
            f"`{backward_owner_initial_range_count}` body ranges and had no exact function.\n"
            f"- Target function immediately after `SharedReturnAnalysisCmd`: `{backward_target_present_after_direct_command}`.\n"
            f"- Owner still contained the target immediately after `SharedReturnAnalysisCmd`: "
            f"`{backward_owner_contains_target_after_direct_command}`.\n"
            f"- Target function after queued analysis: `0x{int(backward_target_function.getEntryPoint().getOffset()):016X}`.\n"
            f"- Owner body still contains the target: `{backward_owner_after.getBody().contains(backward_target)}`.\n"
        )
        cache_history_input = fixture_dir / "test_shared_return_cache_history.exe"
        if not cache_history_input.is_file():
            raise RuntimeError(f"Cache-history fixture executable is missing: {cache_history_input}")
        report_text += "\n".join(run_cached_boundary_history_case(project, cache_history_input)) + "\n"
        report_text += "\n" + instruction_callback_report
        report_text += "\n" + precommit_callback_report
        report_text += "\n" + callback_batching_report
        report_text += "\n" + function_callback_batching_report
        report_text += "\n" + forward_body_overlap_report
        report_text += "\n" + owned_forward_thunk_report
        report_text += "\n" + later_owner_thunk_report
        report_text += "\n" + thunk_placeholder_report
        report_text += "\n" + backward_thunk_placeholder_report
        report_text += "\n" + interleaved_thunk_placeholder_report
        report_text += "\n" + interleaved_target_discovered_report
        report_text += "\n" + interleaved_default_profile_report
        report_text += "\n" + interleaved_aif_profile_report
        report_text += "\n" + late_reference_callback_report
        report_text += "\n" + stale_callback_reference_report
        output_path.write_text(
            report_text,
            encoding="utf-8",
            newline="\n",
        )
        print(f"[+] Wrote {output_path}")
    except Exception as error:
        print(f"ERROR: Shared Return Calls analysis failed: {error}", file=sys.stderr)
        return 1
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
