"""Check whether Ghidra emits Listing code-unit events for accepted end padding."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


def main() -> int:
    """Run ASCII Strings on the small fixture and export changes at its pad byte.

    Returns:
        Zero after the focused event record is written.
    """
    fixture = Path(sys.argv[1]).resolve()
    output = Path(sys.argv[2]).resolve()
    root = Path.cwd()
    runner_path = root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner_path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load shared analyzer configuration from {runner_path}")

    import jpype
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from ghidra.framework.model import DomainObjectListener
    from java.io import File

    runner = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(runner)
    parent = Path(tempfile.mkdtemp(prefix="ghidra_listing_events_"))
    project = None
    listener_proxy = None
    events: list[dict[str, object]] = []
    callback_count = 0
    record_count = 0
    event_types: set[str] = set()
    try:
        project = GhidraProject.createProject(str(parent), "listing_events", False)
        imported = project.importProgram(File(str(fixture)))
        if imported is None:
            raise RuntimeError(f"Ghidra failed to import {fixture}")
        project.saveAs(imported, "/", fixture.name, True)
        project.close(imported)
        program = project.openProgram("/", fixture.name, False)
        enabled, _, _, _, _ = runner.configure_analysis(project, program, "ASCII Strings", [], None)
        symbol = next(iter(program.getSymbolTable().getGlobalSymbols("ascii_alignment_probe")))
        padding = int(symbol.getAddress().getOffset()) + len("Ghidra") + 1

        class Recorder:
            """Retain only Listing change records that overlap the fixture's single pad byte."""

            def domainObjectChanged(self, event):
                """Record bounded change metadata for an affected program event."""
                nonlocal callback_count, record_count
                callback_count += 1
                for record in event:
                    record_count += 1
                    event_types.add(str(record.getEventType()))
                    if not hasattr(record, "getStart"):
                        continue
                    start = record.getStart()
                    end = record.getEnd()
                    if start is None or end is None:
                        continue
                    first = int(start.getOffset())
                    last = int(end.getOffset())
                    if first <= padding <= last:
                        affected = record.getObject()
                        events.append(
                            {
                                "event": str(record.getEventType()),
                                "start": f"0x{first:X}",
                                "end": f"0x{last:X}",
                                "object_type": str(affected.getClass().getName()) if affected is not None else None,
                            }
                        )

        listener = Recorder()
        listener_proxy = jpype.JProxy(DomainObjectListener, inst=listener)
        program.addListener(listener_proxy)
        project.analyze(program)
        program.flushEvents()
        program.removeListener(listener_proxy)
        data = program.getListing().getDataAt(symbol.getAddress())
        result = {
            "enabled_analyzers": enabled,
            "padding_address": f"0x{padding:X}",
            "final_data_end": f"0x{int(data.getMaxAddress().getOffset()):X}" if data is not None else None,
            "callback_count": callback_count,
            "record_count": record_count,
            "event_types": sorted(event_types),
            "events": events,
        }
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(parent, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
