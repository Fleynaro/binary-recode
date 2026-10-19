"""Inspect Ghidra Listing state at sampled native/Ghidra string-end disagreements."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
import time
from bisect import bisect_left, bisect_right
from pathlib import Path


def load_oracle_helpers(repo_root: Path):
    """Load the repository's canonical Ghidra analyzer configuration and string inventory helpers.

    Args:
        repo_root: Backend repository root containing the oracle runner.

    Returns:
        Imported oracle-runner module with its configuration and inventory functions.
    """
    path = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load oracle helpers from {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main() -> int:
    """Run Reference and Create Address Tables, then inspect string-padding code units.

    Returns:
        Zero after the diagnostic JSON is written.

    Raises:
        RuntimeError: If program import or analyzer configuration fails.
    """
    if len(sys.argv) != 4:
        raise RuntimeError("Usage: inspect_listing.py <input.exe> <native-summary.json> <output.json>")
    repo_root = Path.cwd()
    input_path = Path(sys.argv[1]).resolve()
    summary_path = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    native = json.loads(summary_path.read_text(encoding="utf-8"))
    mismatches = native["runs"][0]["strings_oracle"]["mismatch_samples"]
    padding_addresses = set()
    for row in mismatches:
        if row.get("reason") != "native string disagrees with Ghidra's added row":
            continue
        ghidra_end = row.get("ghidra", {}).get("end_address")
        native_end = row.get("native", {}).get("end_address")
        if not ghidra_end or not native_end or ghidra_end[0] is None or native_end[0] is None:
            continue
        padding_addresses.update(range(int(ghidra_end[0], 16) + 1, int(native_end[0], 16) + 1))
    sorted_padding_addresses = sorted(padding_addresses)
    events = []
    counters = {"callbacks": 0, "records": 0, "dropped_events": 0}
    event_types = set()
    import pyghidra

    pyghidra.start()
    # Start the JVM before importing the shared runner so its Ghidra-facing
    # imports resolve through PyGhidra's initialized module finder.
    helpers = load_oracle_helpers(repo_root)
    import jpype
    from ghidra.base.project import GhidraProject
    from ghidra.app.plugin.core.string import StringsAnalyzer
    from ghidra.framework.model import DomainObjectListener
    from ghidra.program.model.listing import Data
    from ghidra.program.util.string import FoundString
    from ghidra.util.task import TaskMonitor
    from ghidra.util.task import TaskMonitor
    from java.io import File

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_cta_string_listing_"))
    project = None
    started = time.perf_counter()
    try:
        project = GhidraProject.createProject(str(project_parent), "cta_string_listing", False)
        imported = project.importProgram(File(str(input_path)))
        if imported is None:
            raise RuntimeError("Ghidra could not import the input executable")
        project.saveAs(imported, "/", input_path.name, True)
        project.close(imported)
        program = project.openProgram("/", input_path.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the input executable")
        helpers.configure_analysis(project, program, "Reference,Create Address Tables,ASCII Strings", [], None)

        class Recorder:
            """Collect bounded Program changes that overlap sampled string padding."""

            def domainObjectChanged(self, event):
                """Record change types and affected address ranges for the target bytes."""
                counters["callbacks"] += 1
                for record in event:
                    counters["records"] += 1
                    event_types.add(str(record.getEventType()))
                    if not hasattr(record, "getStart"):
                        continue
                    start = record.getStart()
                    end = record.getEnd()
                    if start is None or end is None:
                        continue
                    first = int(start.getOffset())
                    last = int(end.getOffset())
                    begin_index = bisect_left(sorted_padding_addresses, first)
                    end_index = bisect_right(sorted_padding_addresses, last)
                    if begin_index == end_index:
                        continue
                    if len(events) >= 2048:
                        counters["dropped_events"] += 1
                        continue
                    events.append(
                        {
                            "event": str(record.getEventType()),
                            "start": f"0x{first:X}",
                            "end": f"0x{last:X}",
                            "overlap_addresses": [
                                f"0x{address:X}"
                                for address in sorted_padding_addresses[begin_index:end_index]
                            ],
                        }
                    )

        listener = Recorder()
        listener_proxy = jpype.JProxy(DomainObjectListener, inst=listener)
        program.addListener(listener_proxy)
        project.analyze(program)
        # Ghidra buffers analysis changes, so drain them before removing the listener.
        program.flushEvents()
        program.removeListener(listener_proxy)

        listing = program.getListing()
        pointer_units = 0
        data_iterator = listing.getDefinedData(program.getMemory().getLoadedAndInitializedAddressSet(), True)
        while data_iterator.hasNext():
            data = data_iterator.next()
            if data.isPointer():
                pointer_units += 1

        padding_samples = []
        for row in mismatches:
            if row.get("reason") != "native string disagrees with Ghidra's added row":
                continue
            ghidra_end = row.get("ghidra", {}).get("end_address")
            native_end = row.get("native", {}).get("end_address")
            if not ghidra_end or not native_end or ghidra_end[0] is None or native_end[0] is None:
                continue
            first = int(ghidra_end[0], 16) + 1
            last = int(native_end[0], 16)
            if first > last:
                continue
            pads = []
            for offset in range(first, last + 1):
                address = program.getAddressFactory().getDefaultAddressSpace().getAddress(offset)
                unit = listing.getCodeUnitContaining(address)
                fact = {"address": f"0x{offset:X}", "unit": "none"}
                if unit is not None:
                    fact["unit"] = "Data" if isinstance(unit, Data) else type(unit).__name__
                    fact["unit_start"] = f"0x{int(unit.getAddress().getOffset()):X}"
                    fact["unit_end"] = f"0x{int(unit.getMaxAddress().getOffset()):X}"
                    if isinstance(unit, Data):
                        fact["defined"] = bool(unit.isDefined())
                        fact["datatype"] = str(unit.getDataType().getName())
                        fact["pointer"] = bool(unit.isPointer())
                pads.append(fact)
            padding_samples.append({"string_address": row["address"], "padding": pads})

        # Re-run Ghidra's own private creation path for one already-created
        # candidate inside a rollback transaction to distinguish state conflicts
        # from differences in the scanner's original candidate stream.
        sample_start = program.getAddressFactory().getDefaultAddressSpace().getAddress(0x14183B008)
        sample_data = listing.getDataAt(sample_start)
        direct_probe = {"address": "0x14183B008", "existing_data": None}
        if sample_data is not None:
            original_length = int(sample_data.getLength())
            original_type = sample_data.getBaseDataType()
            direct_probe["existing_data"] = {
                "length": original_length,
                "end": f"0x{int(sample_data.getMaxAddress().getOffset()):X}",
                "datatype": str(original_type.getName()),
            }
            analyzer = StringsAnalyzer()
            analyzer.optionsChanged(project.getAnalysisOptions(program).getOptions("ASCII Strings"), program)
            method = next(
                candidate
                for candidate in StringsAnalyzer.class_.getDeclaredMethods()
                if str(candidate.getName()) == "createStringIfValid"
                and len(candidate.getParameterTypes()) == 4
            )
            method.setAccessible(True)
            transaction = program.startTransaction("Direct string creation probe")
            try:
                listing.clearCodeUnits(sample_start, sample_data.getMaxAddress(), False)
                found = FoundString(sample_start, original_length, original_type)
                method.invoke(
                    analyzer,
                    found,
                    program,
                    program.getMemory().getAllInitializedAddressSet(),
                    TaskMonitor.DUMMY,
                )
                recreated = listing.getDataAt(sample_start)
                direct_probe["recreated_data"] = {
                    "length": int(recreated.getLength()) if recreated is not None else None,
                    "end": f"0x{int(recreated.getMaxAddress().getOffset()):X}" if recreated is not None else None,
                    "datatype": str(recreated.getBaseDataType().getName()) if recreated is not None else None,
                }
            finally:
                program.endTransaction(transaction, False)

        output = {
            "analyzers": ["Reference", "Create Address Tables", "ASCII Strings"],
            "elapsed_seconds": round(time.perf_counter() - started, 3),
            "defined_pointer_data_count": pointer_units,
            "sampled_string_padding_count": len(padding_samples),
            "string_padding_listing_samples": padding_samples,
            "listing_event_counters": counters,
            "listing_event_types": sorted(event_types),
            "listing_events": events,
            "direct_candidate_probe": direct_probe,
        }
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(output, indent=2) + "\n", encoding="utf-8")
        print(json.dumps({key: value for key, value in output.items() if key not in {"string_padding_listing_samples", "listing_events"}}, indent=2))
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
