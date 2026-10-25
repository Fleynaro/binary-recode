"""Verify a Ghidra Found Code bookmark survives after its accepted target becomes listed code."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


def load_analysis_helpers(repo_root: Path):
    """Load the repository's canonical Ghidra analyzer-selection helper."""
    runner = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load analyzer-selection helpers from {runner}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def find_export(program, name: str):
    """Resolve one exported entry without relying on a linker-selected address."""
    symbols = program.getSymbolTable().getSymbols(name)
    if not symbols.hasNext():
        raise RuntimeError(f"The fixture does not export {name}")
    return symbols.next().getAddress()


def main() -> int:
    """Run the matched Ghidra analyzers and capture both historical bookmark and final pseudo-validity."""
    if len(sys.argv) != 4:
        raise RuntimeError("Usage: run_ghidra_jump_to_next.py <input.exe> <repo-root> <output.json>")
    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()

    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from ghidra.app.util import PseudoDisassembler
    from java.io import File

    helpers = load_analysis_helpers(repo_root)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_reference_jump_to_next_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "reference_jump_to_next", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the jump-to-next fixture")

        selected = "Disassemble Entry Points,Reference,x86 Constant Reference Analyzer"
        enabled, _, parameters, _, _ = helpers.configure_analysis(project, program, selected, [], None)
        if enabled != ["Disassemble Entry Points", "Reference", "x86 Constant Reference Analyzer"]:
            raise RuntimeError(f"Unexpected analyzer set: {enabled}")
        project.analyze(program)

        entry = find_export(program, "reference_jump_to_next_entry")
        references = list(program.getReferenceManager().getReferencesFrom(entry))
        target = next((reference.getToAddress() for reference in references if reference.getToAddress() != entry), None)
        if target is None:
            raise RuntimeError(f"Ghidra did not record the entry LEA reference: {references}")

        listing = program.getListing()
        instruction = listing.getInstructionAt(target)
        bookmarks = []
        iterator = program.getBookmarkManager().getBookmarksIterator()
        while iterator.hasNext():
            bookmark = iterator.next()
            if bookmark.getAddress() == target:
                bookmarks.append({"category": str(bookmark.getCategory()), "comment": str(bookmark.getComment())})

        pseudo_valid = PseudoDisassembler(program).isValidSubroutine(target, False)
        result = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "parameters": parameters,
            "entry": f"0x{int(entry.getOffset()):X}",
            "target": f"0x{int(target.getOffset()):X}",
            "target_instruction": str(instruction) if instruction is not None else None,
            "pseudo_subroutine_valid": bool(pseudo_valid),
            "target_bookmarks": bookmarks,
        }
        found_code = any(bookmark["category"] == "Found Code" for bookmark in bookmarks)
        if pseudo_valid or instruction is None or not found_code:
            raise RuntimeError(f"Ghidra did not preserve the accepted Found Code result after listing: {result}")

        output_path.parent.mkdir(parents=True, exist_ok=True)
        output_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))
        project.close()
        project = None
    finally:
        if project is not None:
            project.close()
        shutil.rmtree(temporary_project, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
