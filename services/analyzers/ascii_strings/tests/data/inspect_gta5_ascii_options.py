"""Inspect the effective Ghidra ASCII Strings options without running auto-analysis."""

from __future__ import annotations

import importlib.util
import json
import sys
import tempfile
from pathlib import Path


def main() -> int:
    """Import GTA5 and report the exact selected analyzer options.

    Returns:
        Zero after the effective options are printed.
    """
    if len(sys.argv) != 2:
        raise RuntimeError("Usage: inspect_gta5_ascii_options.py <input.exe>")
    root = Path(__file__).resolve().parents[5]
    runner_path = root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner_path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load shared analyzer configuration from {runner_path}")

    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from ghidra.app.plugin.core.analysis import AutoAnalysisManager
    from ghidra.program.model.listing import Data
    from java.io import File

    runner = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(runner)
    parent = Path(tempfile.mkdtemp(prefix="ghidra_ascii_options_"))
    project = None
    try:
        project = GhidraProject.createProject(str(parent), "ascii_options", False)
        program = project.importProgram(File(str(Path(sys.argv[1]).resolve())))
        if program is None:
            raise RuntimeError("Ghidra failed to import GTA5.exe")
        project.saveAs(program, "/", Path(sys.argv[1]).name, True)
        project.close(program)
        program = project.openProgram("/", Path(sys.argv[1]).name, False)
        sample_start_offset = 0x14183B008
        address_space = program.getAddressFactory().getDefaultAddressSpace()
        sample_start = address_space.getAddress(sample_start_offset)

        def unit_fact(address):
            """Describe the import-time listing unit at one sample address."""
            unit = program.getListing().getCodeUnitContaining(address)
            fact = {
                "address": f"0x{int(address.getOffset()):X}",
                "byte": f"0x{program.getMemory().getByte(address) & 0xFF:02X}",
                "unit": str(unit.getClass().getSimpleName()) if unit is not None else None,
            }
            if isinstance(unit, Data):
                fact["defined"] = bool(unit.isDefined())
                fact["data_start"] = f"0x{int(unit.getAddress().getOffset()):X}"
                fact["data_end"] = f"0x{int(unit.getMaxAddress().getOffset()):X}"
                fact["datatype"] = str(unit.getDataType().getName())
            return fact

        imported_sample_state = [unit_fact(sample_start.add(delta)) for delta in range(9)]
        enabled, _, parameters, _, _ = runner.configure_analysis(
            project, program, "Reference,Create Address Tables,ASCII Strings", [], None
        )
        ascii_options = {row[0]: row[2] for row in parameters["ASCII Strings"]}
        analysis_manager = AutoAnalysisManager.getAnalysisManager(program)
        analyzer = analysis_manager.getAnalyzer("ASCII Strings")
        runtime_fields = {"class": str(analyzer.getClass().getName()) if analyzer is not None else None}
        if analyzer is not None:
            for field_name in ("endAlignment", "requireNullEnd", "startAlignment"):
                field = analyzer.getClass().getDeclaredField(field_name)
                field.setAccessible(True)
                runtime_fields[field_name] = field.get(analyzer)

        # Probe the exact candidate stream independently of the listing mutation
        # path so we can tell whether the discrepancy begins in search or creation.
        from ghidra.program.model.address import AddressSet
        from ghidra.app.plugin.core.string import StringsAnalyzer
        from ghidra.app.util.importer import MessageLog
        from ghidra.program.util.string import FoundStringCallback, StringSearcher
        from ghidra.util.task import TaskMonitor
        from jpype import JProxy

        candidate_rows = []

        def record_candidate(found_string):
            """Capture only the matcher candidate at the known GTA5 discrepancy."""
            if int(found_string.getAddress().getOffset()) != sample_start_offset:
                return
            candidate_rows.append(
                {
                    "start": f"0x{int(found_string.getAddress().getOffset()):X}",
                    "length": int(found_string.getLength()),
                    "end": f"0x{int(found_string.getEndAddress().getOffset()):X}",
                    "datatype": str(found_string.getDataType().getName()),
                    "value": str(found_string.getString(program.getMemory())),
                }
            )

        searcher = StringSearcher(program, 5, 1, True, True)
        searcher.search(
            AddressSet(sample_start, sample_start.add(0x20)),
            JProxy(FoundStringCallback, dict(stringFound=record_candidate)),
            True,
            TaskMonitor.DUMMY,
        )

        # Run the analyzer's normal callback on only the sample region. This
        # distinguishes callback-time state from the later reflective helper test.
        ascii_analyzer = StringsAnalyzer()
        ascii_analyzer.optionsChanged(project.getAnalysisOptions(program).getOptions("ASCII Strings"), program)
        callback_changed = bool(
            ascii_analyzer.added(
                program,
                AddressSet(sample_start, sample_start.add(0x20)),
                TaskMonitor.DUMMY,
                MessageLog(),
            )
        )
        data_after_callback = program.getListing().getDataAt(sample_start)
        callback_result = {
            "changed": callback_changed,
            "start": f"0x{int(data_after_callback.getAddress().getOffset()):X}" if data_after_callback else None,
            "length": int(data_after_callback.getLength()) if data_after_callback else None,
            "end": f"0x{int(data_after_callback.getMaxAddress().getOffset()):X}" if data_after_callback else None,
            "datatype": str(data_after_callback.getDataType().getName()) if data_after_callback else None,
        }
        print(
            json.dumps(
                {
                    "enabled": enabled,
                    "ascii_strings_options": ascii_options,
                    "analyzer_runtime_fields": runtime_fields,
                    "sample_start": f"0x{sample_start_offset:X}",
                    "imported_sample_state": imported_sample_state,
                    "searcher_candidates": candidate_rows,
                    "targeted_added_callback": callback_result,
                },
                indent=2,
            )
        )
    finally:
        if project is not None:
            project.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
