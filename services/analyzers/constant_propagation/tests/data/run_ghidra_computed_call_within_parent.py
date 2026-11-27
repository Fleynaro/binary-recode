#!/usr/bin/env python3
"""Capture Ghidra's computed-call and overlapping-function behavior for a minimal x64 fixture."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


ANALYZERS = "Disassemble Entry Points,Reference,Subroutine References,x86 Constant Reference Analyzer"


def load_oracle_helpers(repo_root: Path):
    """Load the shared Ghidra analyzer-selection helpers.

    @param repo_root Backend checkout containing the canonical Ghidra runner.
    @return Module exposing the shared analyzer configuration helper.
    @raises RuntimeError When the shared helper module cannot be imported.
    """
    runner = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load Ghidra analyzer helpers from {runner}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def exported_address(program, name: str):
    """Resolve one public MASM label to its Ghidra address.

    @param program Imported Ghidra program containing the fixture's export table.
    @param name Exact public label expected from the deterministic PE builder.
    @return Ghidra address of the exported label.
    @raises RuntimeError When the fixture lacks the requested export.
    """
    symbols = list(program.getSymbolTable().getGlobalSymbols(name))
    if not symbols:
        raise RuntimeError(f"Fixture export is missing: {name}")
    return symbols[0].getAddress()


def function_body(function) -> list[str] | None:
    """Render one function body as inclusive address ranges.

    @param function Ghidra function or `None` for an address without an exact function entry.
    @return Ordered inclusive ranges, or `None` when the function does not exist.
    """
    if function is None:
        return None
    return [
        f"0x{int(item.getMinAddress().getOffset()):X}-0x{int(item.getMaxAddress().getOffset()):X}"
        for item in function.getBody().getAddressRanges()
    ]


def main() -> int:
    """Run the selected x64 reference stages and save the resulting call edge and bodies.

    @return Zero when the Ghidra run completes and writes its JSON result.
    @raises RuntimeError When import, analyzer selection, or analysis fails.
    """
    if len(sys.argv) != 4:
        raise RuntimeError(
            "Usage: run_ghidra_computed_call_within_parent.py <input.exe> <repo-root> <output.json>"
        )
    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output = Path(sys.argv[3]).resolve()
    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    helpers = load_oracle_helpers(repo_root)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_computed_call_overlap_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "computed_call_overlap", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the computed-call fixture")
        enabled, unavailable, parameters, _, _ = helpers.configure_analysis(project, program, ANALYZERS, [], None)
        if set(enabled) != set(ANALYZERS.split(",")):
            raise RuntimeError(f"Unexpected analyzer selection: {enabled}; unavailable: {unavailable}")
        project.analyze(program)

        entry = exported_address(program, "fixture_entry")
        call_site = exported_address(program, "computed_call_site")
        target = exported_address(program, "computed_target")
        manager = program.getFunctionManager()
        references = [
            {
                "target": f"0x{int(reference.getToAddress().getOffset()):X}",
                "type": str(reference.getReferenceType()),
                "source": str(reference.getSource()),
            }
            for reference in program.getReferenceManager().getFlowReferencesFrom(call_site)
        ]
        containing = manager.getFunctionContaining(target)
        result = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "unavailable_analyzers": unavailable,
            "analyzer_parameters": parameters,
            "entry": f"0x{int(entry.getOffset()):X}",
            "call_site": f"0x{int(call_site.getOffset()):X}",
            "target": f"0x{int(target.getOffset()):X}",
            "flow_references_from_call": references,
            "entry_body": function_body(manager.getFunctionAt(entry)),
            "target_function_body": function_body(manager.getFunctionAt(target)),
            "target_containing_function_entry": (
                f"0x{int(containing.getEntryPoint().getOffset()):X}" if containing is not None else None
            ),
        }
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        project.close(program)
        project.close()
        project = None
        return 0
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)


if __name__ == "__main__":
    raise SystemExit(main())
