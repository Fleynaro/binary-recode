"""Generate a flow-override report for Shared Return Calls."""

from __future__ import annotations

import shutil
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
    "shared_return_gap_terminal_source",
    "shared_return_gap_boundary",
    "shared_return_conditional_gap_source",
    "shared_return_conditional_gap_boundary",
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
           before_functions, after_functions, before, after, conditional_target_is_function: bool) -> str:
    """Render post-command state without claiming analyzer provenance the harness cannot prove.

    @param input_path Executable analyzed by the isolated fixture project.
    @param enabled Boolean Ghidra analysis options enabled by the fixture.
    @param command_scope_names Seeded function symbols passed to SharedReturnAnalysisCmd.
    @param before_functions Function inventory captured before the command and queued analysis.
    @param after_functions Function inventory captured after queued project analysis.
    @param before Jump-flow rows captured before the command and queued analysis.
    @param after Jump-flow rows captured after queued project analysis.
    @param conditional_target_is_function Whether the conditional candidate exists after all queued analyzers run.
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
            f"- **Unconditional candidate with a conditional sibling edge present after all queued work:** "
            f"`{conditional_target_is_function}`. The command filters conditional jump sources, but its contiguous "
            "pass still considers the separate unconditional source; final membership also includes any later queued "
            "analysis and is not used alone to assign provenance.",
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
    output_path = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else fixture_dir / "test_shared_return_calls.md"
    if not input_path.is_file():
        print(f"ERROR: executable does not exist: {input_path}", file=sys.stderr)
        return 2
    import pyghidra
    pyghidra.start()
    from ghidra.base.project import GhidraProject

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_shared_return_calls_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "shared_return_calls", False)
        program = import_and_reopen(project, input_path)
        print("[fixture] imported PE", flush=True)
        prepare_disassembly(program)
        print("[fixture] disassembled executable blocks", flush=True)
        seeded_functions = seed_destination_functions(program)
        print("[fixture] seeded functions and cropped source bodies", flush=True)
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

        command_scope_names = [
            "shared_return_gap_source",
            "shared_return_gap_jump_source",
            "shared_return_gap_jump_boundary",
            "shared_return_gap_terminal_source",
            "shared_return_gap_boundary",
            "shared_return_target",
            "shared_return_conditional_gap_source",
            "shared_return_conditional_gap_boundary",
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
        conditional_candidate_target = jump_target_for_function(
            program, seeded_functions["shared_return_conditional_gap_source"]
        )
        conditional_incoming = program.getReferenceManager().getReferencesTo(conditional_candidate_target)
        has_conditional_incoming = False
        while conditional_incoming.hasNext():
            if conditional_incoming.next().getReferenceType().isConditional():
                has_conditional_incoming = True
                break
        if not has_conditional_incoming:
            raise RuntimeError("The conditional target fixture has no decoded conditional incoming reference")
        if program.getFunctionManager().getFunctionAt(conditional_candidate_target) is not None:
            raise RuntimeError("The conditional target was seeded before Shared Return analysis")
        print(
            f"[fixture] conditional candidate target=0x{int(conditional_candidate_target.getOffset()):016X}; "
            "conditional incoming reference exists; target function is absent before analysis"
        )
        fallthrough_target = jump_target_for_function(program, seeded_functions["shared_return_gap_source"])
        jump_thunk_target = jump_target_for_function(
            program, seeded_functions["shared_return_gap_jump_source"]
        )
        terminal_target = jump_target_for_function(program, seeded_functions["shared_return_gap_terminal_source"])
        jump_thunk_instruction = program.getListing().getInstructionAt(jump_thunk_target)
        if jump_thunk_instruction is None:
            raise RuntimeError("The unconditional-JMP thunk candidate was not decoded before Shared Return analysis")
        from ghidra.program.model.symbol import RefType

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
        output_path.write_text(
            render(input_path, enabled, command_scope_names, before_functions, after_functions, before, after,
                   conditional_target_is_function),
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
