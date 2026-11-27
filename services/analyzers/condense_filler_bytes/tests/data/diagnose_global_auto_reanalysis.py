#!/usr/bin/env python3
"""Read-only Ghidra 12.3 diagnostic for Auto filler reselection after alignment creation."""

from __future__ import annotations

import shutil
import tempfile
from pathlib import Path


def alignment_rows(program):
    """Return current AlignmentDataType ranges and their first raw byte."""
    rows = []
    iterator = program.getListing().getDefinedData(True)
    while iterator.hasNext():
        data = iterator.next()
        if data.getDataType().getName() == "Alignment":
            value = program.getMemory().getByte(data.getMinAddress()) & 0xFF
            rows.append((int(data.getMinAddress().getOffset()), int(data.getLength()), value))
    return sorted(rows)


def undefined_boundary_observations(program):
    """Count the Java Auto samples from the exact Listing factory and byte-code-string path."""
    from ghidra.program.util import ProgramUtilities

    counts = {}
    listing = program.getListing()
    functions = listing.getFunctions(True)
    while functions.hasNext():
        function = functions.next()
        boundary = function.getBody().getMaxAddress().next()
        data = listing.getUndefinedDataAt(boundary)
        if data is None:
            continue
        pattern = str(ProgramUtilities.getByteCodeString(data))
        counts[pattern] = counts.get(pattern, 0) + 1
    return counts


def main() -> int:
    """Analyze the aggregate fixture in a disposable project, invoke Auto twice, and print observed deltas."""
    import pyghidra

    pyghidra.start()
    from ghidra.app.analyzers import CondenseFillerBytesAnalyzer
    from ghidra.app.util.importer import MessageLog
    from ghidra.base.project import GhidraProject
    from ghidra.framework.options import OptionType
    from ghidra.util.task import TaskMonitor
    from java.io import File

    worktree = Path(__file__).resolve().parents[5]
    tasks_directory = worktree / "tasks"
    input_path = worktree / "services" / "analyzers" / "tests" / "data" / "test_analyzers_integration.exe"
    if not input_path.is_file():
        raise FileNotFoundError("Aggregate analyzer fixture is missing: " + str(input_path))

    project_directory = Path(tempfile.mkdtemp(prefix="ghidra_cfb_auto_diagnostic_", dir=str(tasks_directory)))
    project = None
    try:
        project = GhidraProject.createProject(str(project_directory), "cfb_auto_reanalysis", False)
        program = project.importProgram(File(str(input_path)))
        if program is None:
            raise RuntimeError("Ghidra failed to import the aggregate PE fixture")
        project.saveAs(program, "/", input_path.name, True)
        project.save(program)
        project.close()
        project = GhidraProject.openProject(str(project_directory), "cfb_auto_reanalysis", True)
        program = project.openProgram("/", input_path.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the aggregate PE fixture")

        options = project.getAnalysisOptions(program)
        for option_name in options.getOptionNames():
            normalized_name = str(option_name).replace(" ", "").lower()
            if normalized_name in ("pdbuniversal", "pdbmsdia", "windowsresourcereference") and \
                    options.getType(option_name) == OptionType.BOOLEAN_TYPE:
                options.setBoolean(option_name, False)
        options.setBoolean("Condense Filler Bytes", True)
        options.setString("Condense Filler Bytes.Filler Value", "Auto")
        options.setInt("Condense Filler Bytes.Minimum number of sequential bytes", 1)
        project.analyze(program)

        first_rows = alignment_rows(program)
        analyzer = CondenseFillerBytesAnalyzer()
        analyzer.optionsChanged(options, program)
        if not first_rows:
            # Some PyGhidra import paths consume the initial BYTE event before analyzers are enabled.
            analyzer.added(program, program.getMemory().getAllInitializedAddressSet(), TaskMonitor.DUMMY,
                           MessageLog())
            first_rows = alignment_rows(program)
        first_samples = undefined_boundary_observations(program)
        print("function_count=" + str(program.getFunctionManager().getFunctionCount()))
        print("first-pass_alignment_count=" + str(len(first_rows)))
        print("first-pass_undefined_boundary_histogram=" + repr(first_samples))
        print("first-pass_alignment_first_bytes=" + repr(sorted({row[2] for row in first_rows})))

        # This repeats the Java analyzer on the same Listing, matching an explicit second Auto callback.
        changed = analyzer.added(program, program.getMemory().getAllInitializedAddressSet(), TaskMonitor.DUMMY,
                                 MessageLog())
        second_rows = alignment_rows(program)
        first_starts = {row[0] for row in first_rows}
        added_rows = [row for row in second_rows if row[0] not in first_starts]
        print("second-pass-added_alignment_count=" + str(len(added_rows)))
        print("second-pass-added_alignments=" + repr(added_rows))
        print("second-pass-undefined_boundary_histogram=" + repr(undefined_boundary_observations(program)))
        print("analyzer_added_return=" + str(changed))
    finally:
        if project is not None:
            if "program" in locals():
                project.close(program)
            project.close()
        shutil.rmtree(project_directory, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
