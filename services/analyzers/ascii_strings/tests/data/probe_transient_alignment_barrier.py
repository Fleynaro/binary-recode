"""Probe whether transient Listing ownership can leave a short string extent after the owner is cleared.

This small GTA5-shaped fixture check separates analyzer scheduling from byte recognition. It runs the original
Ghidra ASCII analyzer against the existing `ascii_alignment_probe` string while its single zero padding byte
is temporarily defined as data, clears that temporary owner, retries the analyzer without clearing the string,
and finally clears the string itself before replaying the analyzer. The output records each Listing boundary so
an observed shorter final string can be compared directly with the clean native fixture result.
"""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
import time
from pathlib import Path


ANALYZER_NAME = "ASCII Strings"
VISIBLE_TEXT = "Ghidra"


def load_oracle_helpers(repo_root: Path):
    """Load the canonical Ghidra analyzer configuration helper.

    Args:
        repo_root: Repository root that contains the shared oracle runner.

    Returns:
        Imported module exposing the project's analyzer-selection contract.

    Raises:
        RuntimeError: If the shared runner cannot be imported.
    """
    runner_path = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner_path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load shared analyzer configuration from {runner_path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def fixture_symbol(program, name: str):
    """Find an imported fixture symbol by its stable exported name.

    Args:
        program: Open Ghidra program containing the test PE.
        name: Exported C-linkage symbol to locate.

    Returns:
        The first matching global symbol, or `None` when the fixture is malformed.
    """
    return next(iter(program.getSymbolTable().getGlobalSymbols(name)), None)


def listing_unit_fact(program, address) -> dict[str, object]:
    """Capture the Listing owner at one byte without retaining program objects.

    Args:
        program: Open Ghidra program whose Listing is inspected.
        address: Address of the transient or restored padding byte.

    Returns:
        JSON-safe unit type, range, and undefined-data state.
    """
    from ghidra.program.model.listing import Data

    unit = program.getListing().getCodeUnitContaining(address)
    if unit is None:
        return {"unit": None}
    result: dict[str, object] = {
        "unit": type(unit).__name__,
        "start": f"0x{int(unit.getMinAddress().getOffset()):X}",
        "end": f"0x{int(unit.getMaxAddress().getOffset()):X}",
    }
    if isinstance(unit, Data):
        result["defined"] = bool(unit.isDefined())
        result["datatype"] = str(unit.getDataType().getName())
    return result


def string_fact(program, address) -> dict[str, object]:
    """Capture the string extent and displayed value beginning at one fixture symbol.

    Args:
        program: Open Ghidra program whose Listing is inspected.
        address: Exported string start address.

    Returns:
        JSON-safe datatype, visible value, byte length, and inclusive end address.
    """
    data = program.getListing().getDataAt(address)
    if data is None or not data.isDefined():
        return {"defined": False}
    start_offset = int(data.getMinAddress().getOffset())
    end_offset = int(data.getMaxAddress().getOffset())
    return {
        "defined": True,
        "datatype": str(data.getDataType().getName()),
        "value": str(data.getValue()),
        "length": end_offset - start_offset + 1,
        "start": f"0x{start_offset:X}",
        "end": f"0x{end_offset:X}",
    }


def run_ascii_callback(program, analyzer) -> bool:
    """Replay the configured ASCII analyzer inside a program transaction.

    Args:
        program: Open Ghidra program being modified.
        analyzer: Registered ASCII Strings analyzer instance.

    Returns:
        Whether Ghidra reports that the callback changed program data.
    """
    from ghidra.app.util.importer import MessageLog
    from ghidra.util.task import TaskMonitor

    transaction = program.startTransaction("Replay ASCII Strings for transient Listing probe")
    try:
        changed = bool(analyzer.added(program, program.getMemory(), TaskMonitor.DUMMY, MessageLog()))
    finally:
        program.endTransaction(transaction, True)
    program.flushEvents()
    return changed


def main() -> int:
    """Run the bounded transient-owner scenario and write its JSON evidence.

    Returns:
        Zero after the expected 7-byte then 8-byte extents are recorded.

    Raises:
        RuntimeError: If Ghidra, the fixture, or a scenario assertion fails.
    """
    if len(sys.argv) != 3:
        raise RuntimeError("Usage: probe_transient_alignment_barrier.py <input.exe> <output.json>")
    executable = Path(sys.argv[1]).resolve()
    output_path = Path(sys.argv[2]).resolve()
    if not executable.is_file():
        raise RuntimeError(f"Fixture executable does not exist: {executable}")

    import pyghidra

    pyghidra.start()
    from ghidra.app.plugin.core.analysis import AutoAnalysisManager
    from ghidra.base.project import GhidraProject
    from ghidra.program.model.data import ByteDataType
    from java.io import File

    repo_root = Path(__file__).resolve().parents[5]
    helpers = load_oracle_helpers(repo_root)
    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_transient_string_owner_"))
    project = None
    total_started = time.perf_counter()
    try:
        project = GhidraProject.createProject(str(project_parent), "transient_string_owner", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the imported fixture")

        enabled, _, _, _, _ = helpers.configure_analysis(project, program, ANALYZER_NAME, [], None)
        if set(enabled) != {ANALYZER_NAME}:
            raise RuntimeError(f"Unexpected analyzer selection: {enabled}")
        symbol = fixture_symbol(program, "ascii_alignment_probe")
        if symbol is None:
            raise RuntimeError("Fixture symbol was not imported: ascii_alignment_probe")
        string_start = symbol.getAddress()
        padding_address = string_start.add(len(VISIBLE_TEXT) + 1)
        listing = program.getListing()

        transaction = program.startTransaction("Install temporary byte owner for ASCII probe")
        try:
            listing.createData(padding_address, ByteDataType.dataType)
        finally:
            program.endTransaction(transaction, True)
        temporary_owner = listing_unit_fact(program, padding_address)

        analysis_started = time.perf_counter()
        project.analyze(program)
        analysis_seconds = time.perf_counter() - analysis_started
        after_initial_ascii = string_fact(program, string_start)

        transaction = program.startTransaction("Remove temporary byte owner")
        try:
            listing.clearCodeUnits(padding_address, padding_address, False)
        finally:
            program.endTransaction(transaction, True)
        program.flushEvents()
        after_owner_cleared = {
            "padding": listing_unit_fact(program, padding_address),
            "string": string_fact(program, string_start),
        }

        analyzer = AutoAnalysisManager.getAnalysisManager(program).getAnalyzer(ANALYZER_NAME)
        if analyzer is None:
            raise RuntimeError("Ghidra did not retain the registered ASCII Strings analyzer")
        existing_string_callback_changed = run_ascii_callback(program, analyzer)
        after_existing_string_retry = string_fact(program, string_start)

        transaction = program.startTransaction("Clear short string before clean ASCII replay")
        try:
            existing = listing.getDataAt(string_start)
            if existing is not None:
                listing.clearCodeUnits(existing.getMinAddress(), existing.getMaxAddress(), False)
        finally:
            program.endTransaction(transaction, True)
        program.flushEvents()
        clean_replay_changed = run_ascii_callback(program, analyzer)
        after_clean_replay = string_fact(program, string_start)

        if after_initial_ascii.get("length") != 7:
            raise RuntimeError(f"Expected a 7-byte string while padding is defined: {after_initial_ascii}")
        if after_owner_cleared["padding"].get("defined") is not False:
            raise RuntimeError(f"Expected undefined padding after the temporary owner is removed: {after_owner_cleared}")
        if after_existing_string_retry.get("length") != 7:
            raise RuntimeError(f"Retry unexpectedly widened the existing string: {after_existing_string_retry}")
        if after_clean_replay.get("length") != 8:
            raise RuntimeError(f"Expected an 8-byte string after clearing the short string: {after_clean_replay}")

        result = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "string_start": f"0x{int(string_start.getOffset()):X}",
            "padding_address": f"0x{int(padding_address.getOffset()):X}",
            "temporary_owner_before_analysis": temporary_owner,
            "after_initial_ascii_analysis": after_initial_ascii,
            "after_temporary_owner_removed": after_owner_cleared,
            "existing_string_retry_changed": existing_string_callback_changed,
            "after_existing_string_retry": after_existing_string_retry,
            "clean_replay_changed": clean_replay_changed,
            "after_clean_replay": after_clean_replay,
            "analysis_seconds": round(analysis_seconds, 3),
            "total_seconds": round(time.perf_counter() - total_started, 3),
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        project.save(program)
    finally:
        if project is not None:
            if "program" in locals():
                project.close(program)
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
