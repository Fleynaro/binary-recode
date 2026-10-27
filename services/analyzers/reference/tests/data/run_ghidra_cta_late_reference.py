"""Check that Ghidra reprocesses references from code decoded by its late CTA phase."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


def load_helpers(path: Path):
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load oracle helpers from {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main() -> int:
    import pyghidra

    pyghidra.start()
    from ghidra.app.plugin.core.analysis import AnalyzerJsonlTrace
    from ghidra.base.project import GhidraProject
    from java.io import File

    AnalyzerJsonlTrace.configureFromEnvironment()

    executable = Path(sys.argv[1]).resolve()
    runner_path = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()
    helpers = load_helpers(runner_path)
    temp_project = Path(tempfile.mkdtemp(prefix="ghidra_cta_late_reference_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temp_project), "cta_late_reference", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra failed to import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the imported fixture")

        enabled, _, _, _, _ = helpers.configure_analysis(project, program, "Create Address Tables,Reference", [], None)
        if enabled != ["Create Address Tables", "Reference"]:
            raise RuntimeError(f"Unexpected analyzer set: {enabled}")
        project.analyze(program)

        symbol_table = program.getSymbolTable()
        text = symbol_table.getSymbols("cta_late_reference_text").next().getAddress()
        table = symbol_table.getSymbols("cta_late_reference_table").next().getAddress()
        listing = program.getListing()
        string_data = listing.getDataAt(text)
        target = symbol_table.getSymbols("cta_late_reference_target").next().getAddress()
        code = listing.getInstructionAt(target)
        incoming = program.getReferenceManager().getReferencesTo(text)
        incoming_rows = []
        while incoming.hasNext():
            ref = incoming.next()
            incoming_rows.append({"from": f"0x{int(ref.getFromAddress().getOffset()):X}", "type": str(ref.getReferenceType())})
        result = {
            "enabled_analyzers": enabled,
            "table_address": f"0x{int(table.getOffset()):X}",
            "target_address": f"0x{int(target.getOffset()):X}",
            "target_instruction": str(code) if code is not None else None,
            "string_address": f"0x{int(text.getOffset()):X}",
            "string_length": int(string_data.getLength()) if string_data is not None else None,
            "string_value": str(string_data.getValue()) if string_data is not None else None,
            "incoming_references": incoming_rows,
        }
        if string_data is None or str(string_data.getValue()) != "late-cta-reference":
            raise RuntimeError(f"Ghidra Reference did not materialize the CTA target string: {result}")
        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        project.close()
        project = None
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temp_project, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
