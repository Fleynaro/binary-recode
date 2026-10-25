"""Capture Ghidra Reference's instruction-derived Found Code bookmark on a minimal PE fixture."""

from __future__ import annotations

import importlib.util
import json
import shutil
import sys
import tempfile
from pathlib import Path


def load_analysis_helpers(repo_root: Path):
    """Load the repository's canonical Ghidra analyzer-selection helper.

    @param repo_root Backend repository containing the oracle runner.
    @return Imported helper module exposing `configure_analysis`.
    @raises RuntimeError If the helper cannot be loaded from the supplied repository root.
    """
    runner = repo_root / "tests" / "ghidra_analysis_oracle" / "data" / "run_ghidra.py"
    spec = importlib.util.spec_from_file_location("ghidra_oracle_runner", runner)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Could not load analyzer-selection helpers from {runner}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def find_export(program, name: str):
    """Resolve the fixture entry export without depending on its linker-selected address.

    @param program Imported Ghidra program containing the PE export table.
    @param name Exact exported symbol name to resolve.
    @return Address of the first matching exported symbol.
    @raises RuntimeError If the expected export is absent.
    """
    symbols = program.getSymbolTable().getSymbols(name)
    if not symbols.hasNext():
        raise RuntimeError(f"The fixture does not export {name}")
    return symbols.next().getAddress()


def references_from(program, source):
    """Collect a bounded source instruction reference set as address strings.

    @param program Analyzed Ghidra program whose ReferenceManager contains operand relations.
    @param source Entry address whose direct non-flow operand points to hidden code.
    @return Target addresses observed from the entry instruction.
    """
    targets = []
    for reference in program.getReferenceManager().getReferencesFrom(source):
        targets.append(reference.getToAddress())
    return targets


def bookmarks_at(program, address):
    """Collect bookmark category/comment pairs at one candidate target.

    @param program Analyzed Ghidra program whose bookmark manager owns analysis annotations.
    @param address Candidate code address to inspect.
    @return Bookmark category/comment pairs for that address.
    """
    iterator = program.getBookmarkManager().getBookmarksIterator()
    rows = []
    while iterator.hasNext():
        bookmark = iterator.next()
        if bookmark.getAddress() == address:
            rows.append({"category": str(bookmark.getCategory()), "comment": str(bookmark.getComment())})
    return rows


def main() -> int:
    """Run Disassemble Entry Points, Reference, and x86 Constant Reference, then assert the target bookmark.

    @return Zero when Ghidra creates the expected Found Code bookmark.
    @raises RuntimeError If arguments, analyzer selection, or expected behavior differ.
    """
    if len(sys.argv) != 4:
        raise RuntimeError("Usage: run_ghidra_found_code_bookmark.py <input.exe> <repo-root> <output.json>")
    executable = Path(sys.argv[1]).resolve()
    repo_root = Path(sys.argv[2]).resolve()
    output_path = Path(sys.argv[3]).resolve()

    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File

    helpers = load_analysis_helpers(repo_root)
    temporary_project = Path(tempfile.mkdtemp(prefix="ghidra_reference_found_code_bookmark_"))
    project = None
    try:
        project = GhidraProject.createProject(str(temporary_project), "reference_found_code_bookmark", False)
        imported = project.importProgram(File(str(executable)))
        if imported is None:
            raise RuntimeError(f"Ghidra could not import {executable}")
        project.saveAs(imported, "/", executable.name, True)
        project.close(imported)
        program = project.openProgram("/", executable.name, False)
        if program is None:
            raise RuntimeError("Ghidra could not reopen the Found Code fixture")

        selected = "Disassemble Entry Points,Reference,x86 Constant Reference Analyzer"
        enabled, _, parameters, _, _ = helpers.configure_analysis(project, program, selected, [], None)
        if enabled != ["Disassemble Entry Points", "Reference", "x86 Constant Reference Analyzer"]:
            raise RuntimeError(f"Unexpected analyzer set: {enabled}")
        project.analyze(program)

        entry = find_export(program, "reference_found_code_entry")
        targets = references_from(program, entry)
        listing = program.getListing()
        instruction = listing.getInstructionAt(entry)
        target = next((candidate for candidate in targets if candidate != entry), None)
        if target is None:
            raw_entrypoints = []
            entrypoint_iterator = program.getSymbolTable().getExternalEntryPointIterator()
            while entrypoint_iterator.hasNext():
                raw_entrypoints.append(f"0x{int(entrypoint_iterator.next().getOffset()):X}")
            raise RuntimeError(
                "Ghidra did not record the entry LEA target; "
                f"entry=0x{int(entry.getOffset()):X}, instruction={instruction}, "
                f"bytes={instruction.getBytes() if instruction is not None else None}, "
                f"enabled={enabled}, external_entrypoints={raw_entrypoints}, references={targets}"
            )
        target_bookmarks = bookmarks_at(program, target)
        cmov_instruction = listing.getInstructionAt(target.add(3))
        if cmov_instruction is None or str(cmov_instruction.getMnemonicString()) != "CMOVL":
            raise RuntimeError(f"The target's JMP path did not reach the CMOV probe: {cmov_instruction}")
        cmov_is_fallthrough = bool(cmov_instruction.getFlowType().isFallthrough())
        result = {
            "input": str(executable),
            "enabled_analyzers": enabled,
            "parameters": parameters,
            "entry": f"0x{int(entry.getOffset()):X}",
            "entry_instruction": str(instruction) if instruction is not None else None,
            "entry_reference_targets": [f"0x{int(address.getOffset()):X}" for address in targets],
            "target": f"0x{int(target.getOffset()):X}",
            "target_instruction": str(listing.getInstructionAt(target)),
            "cmov_instruction": str(cmov_instruction),
            "cmov_flow_type": str(cmov_instruction.getFlowType()),
            "cmov_is_fallthrough": cmov_is_fallthrough,
            "target_is_function": program.getFunctionManager().getFunctionAt(target) is not None,
            "target_bookmarks": target_bookmarks,
        }
        expected = {"category": "Found Code", "comment": "Found code from operand reference"}
        if expected not in target_bookmarks:
            raise RuntimeError(f"Ghidra did not create the expected bookmark: {result}")
        if not cmov_is_fallthrough:
            raise RuntimeError(f"Ghidra did not classify CMOV's internal p-code branch as instruction fall-through: {result}")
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
