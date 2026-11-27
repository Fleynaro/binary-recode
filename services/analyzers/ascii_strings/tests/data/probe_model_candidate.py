#!/usr/bin/env python3
"""Verify a GTA5 string-model candidate with Ghidra's standalone ASCII Strings analyzer."""

from __future__ import annotations

import argparse
import json
import shutil
import sys
import tempfile
from pathlib import Path


EXPECTED_VALUE = "33s?33s?33s?33s?"
EXPECTED_ACCEPTED = False
SYMBOL_NAME = "ascii_gta5_33s_question"


def main() -> int:
    """Run only Ghidra's ASCII Strings analyzer and record the candidate's resulting Listing data.

    Returns:
        Zero when Ghidra creates the exact candidate string, or a nonzero status when it does not.
    """
    fixture_dir = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", nargs="?", type=Path, default=fixture_dir / "test_ascii_model_candidates.exe")
    parser.add_argument("--output", type=Path, help="Write the structured probe result to this JSON file.")
    arguments = parser.parse_args(sys.argv[1:])
    input_path = arguments.input.resolve()
    if not input_path.is_file():
        print(f"Input file does not exist: {input_path}", file=sys.stderr)
        return 2

    import pyghidra

    pyghidra.start()
    from ghidra.base.project import GhidraProject
    from java.io import File
    from ghidra.framework.options import OptionType

    project_parent = Path(tempfile.mkdtemp(prefix="ghidra_ascii_model_candidate_"))
    project = None
    try:
        project = GhidraProject.createProject(str(project_parent), "ascii_model_candidate", False)
        imported = project.importProgram(File(str(input_path)))
        if imported is None:
            raise RuntimeError("Ghidra failed to import the model-candidate fixture executable")
        project.saveAs(imported, "/", input_path.name, True)
        project.save(imported)
        project.close()
        project = GhidraProject.openProject(str(project_parent), "ascii_model_candidate", True)
        program = project.openProgram("/", input_path.name, False)
        if program is None:
            raise RuntimeError("Ghidra failed to reopen the model-candidate fixture program")

        options = project.getAnalysisOptions(program)
        for name in options.getOptionNames():
            if "." not in str(name) and options.getType(name) == OptionType.BOOLEAN_TYPE:
                options.setBoolean(name, str(name) == "ASCII Strings")
        effective_options = options.getOptions("ASCII Strings")
        project.analyze(program)

        symbols = list(program.getSymbolTable().getGlobalSymbols(SYMBOL_NAME))
        if not symbols:
            raise RuntimeError(f"Fixture symbol was not imported: {SYMBOL_NAME}")
        address = symbols[0].getAddress()
        data = program.getListing().getDataAt(address)
        data_type = str(data.getDataType().getName()) if data is not None and data.isDefined() else None
        value = str(data.getValue()) if data_type is not None else None
        result = {
            "input": str(input_path),
            "analyzer": "ASCII Strings",
            "symbol": SYMBOL_NAME,
            "address": f"0x{int(address.getOffset()):X}",
            "minimum_length": str(effective_options.getValueAsString("Minimum String Length")),
            "start_alignment": str(effective_options.getValueAsString("String Start Alignment")),
            "end_alignment": int(effective_options.getInt("String end alignment", 4)),
            "require_null_termination": bool(effective_options.getBoolean("Require Null Termination", True)),
            "data_type": data_type,
            "data_length": int(data.getLength()) if data_type is not None else None,
            "value": value,
        "accepted": data_type is not None and "string" in data_type.lower() and value == EXPECTED_VALUE,
        "expected_accepted": EXPECTED_ACCEPTED,
        }
        rendered = json.dumps(result, indent=2, sort_keys=True)
        if arguments.output is None:
            print(rendered)
        else:
            output_path = arguments.output.resolve()
            output_path.parent.mkdir(parents=True, exist_ok=True)
            output_path.write_text(rendered + "\n", encoding="utf-8", newline="\n")
            print(f"[+] Wrote {output_path}")
        return 0 if result["accepted"] == EXPECTED_ACCEPTED else 1
    finally:
        if project is not None:
            if "program" in locals():
                project.save(program)
                project.close(program)
            project.close()
        shutil.rmtree(project_parent, ignore_errors=True)


if __name__ == "__main__":
    raise SystemExit(main())
