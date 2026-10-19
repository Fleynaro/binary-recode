"""Compare real Java dependency behavior against the independent native CLI.

No PyGhidra is imported or executed. Locked original Java classes are compiled
directly. SourceType/RefType documentation-only imports are removed in build-tree
copies; every method body remains unchanged. Existing Ghidra support JARs provide
the real weak-set, reflection and StringUtils dependencies of the monitor/log probe.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import time


def run_command(command: list[str], output: Path, label: str, measurements: list[dict]) -> None:
    """Run a bounded synchronous command and retain its duration and diagnostic log.

    @param command argument vector; no shell interpretation is used.
    @param output build-tree artifact directory.
    @param label stable command category used for log naming.
    @param measurements mutable timing records retained even after a command failure.
    @raises RuntimeError when the command fails or exceeds the 120-second bound.
    """
    started = time.perf_counter()
    record = {"command": label, "status": "running"}
    measurements.append(record)
    try:
        with (output / f"{label}.log").open("w", encoding="utf-8") as log:
            result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, timeout=120, check=False)
        record.update(status="passed" if result.returncode == 0 else "failed", exit_code=result.returncode)
        if result.returncode:
            raise RuntimeError(f"{label} failed with exit code {result.returncode}; inspect {label}.log")
    except subprocess.TimeoutExpired as error:
        record.update(status="timed_out")
        raise RuntimeError(f"{label} exceeded 120 seconds; inspect {label}.log") from error
    except OSError as error:
        record.update(status="failed", error_type=type(error).__name__)
        raise RuntimeError(f"{label} could not start: {error}") from error
    finally:
        record["seconds"] = round(time.perf_counter() - started, 6)


def main() -> int:
    """Compile actual Java sources and compare complete probe JSON, preserving every array order.

    @return zero for identical observations, one on source/compile/run/output differences.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", default=os.environ.get("GHIDRA_SOURCE_DIR"))
    parser.add_argument("--native", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--support-install", type=Path, default=os.environ.get("GHIDRA_INSTALL_DIR"),
                        help="Ghidra installation providing existing support JARs for the original-source probe.")
    arguments = parser.parse_args()
    output = arguments.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    measurements: list[dict] = []
    summary: dict = {"status": "failed", "measurements": measurements}
    started = time.perf_counter()
    try:
        if not arguments.source_root:
            raise RuntimeError("Set GHIDRA_SOURCE_DIR or pass --source-root to select the locked original source.")
        source_root = Path(arguments.source_root).resolve()
        module = Path(__file__).resolve().parent.parent
        source_lock = json.loads((module / "SOURCE_LOCK.json").read_text(encoding="utf-8"))
        filenames = ("AnalysisPriority.java", "AnalyzerType.java", "PriorityQueue.java", "SourceType.java", "RefType.java", "FlowType.java", "DataRefType.java",
                     "UsrException.java", "CancelledException.java", "CancelledListener.java", "TaskMonitor.java",
                     "StubTaskMonitor.java", "TaskMonitorAdapter.java", "MessageLog.java")
        sources: list[str] = []
        for filename in filenames:
            entry = next(item for item in source_lock["files"] if Path(item["path"]).name == filename)
            original = source_root / entry["path"]
            text = original.read_text(encoding="utf-8")
            if hashlib.sha256(text.encode("utf-8")).hexdigest() != entry["sha256_lf"]:
                raise RuntimeError(f"Locked original changed: {entry['path']}; review before regenerating the lock.")
            if filename in ("SourceType.java", "RefType.java"):
                unused_imports = {
                    "SourceType.java": ["import ghidra.program.model.listing.Program;"],
                    "RefType.java": ["import ghidra.program.model.address.Address;", "import ghidra.program.model.block.CodeBlock;",
                                     "import ghidra.program.model.listing.CodeUnit;", "import ghidra.program.model.listing.Instruction;",
                                     "import ghidra.program.model.pcode.PcodeOp;"],
                }[filename]
                for unused_import in unused_imports:
                    if text.count(unused_import) != 1:
                        raise RuntimeError(f"{filename}'s documentation-only imports changed; review probe setup.")
                    text = text.replace(unused_import, "")
                generated = output / "reference-sources" / "ghidra/program/model/symbol" / filename
                generated.parent.mkdir(parents=True, exist_ok=True)
                generated.write_text(text, encoding="utf-8")
                sources.append(str(generated))
            else:
                sources.append(str(original))
        classes = output / "reference-classes"
        classes.mkdir(exist_ok=True)
        if arguments.support_install is None:
            raise RuntimeError("Set GHIDRA_INSTALL_DIR or pass --support-install for the original weak-set/log support JARs.")
        support = arguments.support_install.resolve()
        support_jars = []
        for framework in ("Generic", "Utility"):
            built = source_root / f"Ghidra/Framework/{framework}/build/libs/{framework}.jar"
            installed = support / f"Ghidra/Framework/{framework}/lib/{framework}.jar"
            selected = built if built.is_file() else installed
            if not selected.is_file():
                raise RuntimeError(f"Build the original {framework} JAR or provide a complete --support-install.")
            support_jars.append(selected)
        commons = sorted((support / "Ghidra/Framework/Generic/lib").glob("commons-lang3-*.jar"))
        if len(commons) != 1:
            raise RuntimeError("Expected one installed commons-lang3 JAR for the actual original MessageLog dependency.")
        support_jars.extend(commons)
        summary["support_jars"] = [{"name": item.name, "sha256": hashlib.file_digest(item.open("rb"), "sha256").hexdigest()}
                                   for item in support_jars]
        compile_classpath = os.pathsep.join(str(item) for item in support_jars)
        run_classpath = os.pathsep.join([str(classes), compile_classpath])
        run_command(["javac", "-cp", compile_classpath, "-d", str(classes), *sources, str(module / "tools/ContractProbe.java")],
                    output, "javac", measurements)
        run_command(["java", "-cp", run_classpath, "ContractProbe", str(output / "java-contracts.json")],
                    output, "java-probe", measurements)
        run_command([str(arguments.native.resolve()), "--contracts-json", str(output / "native-contracts.json")],
                    output, "native-probe", measurements)
        expected = json.loads((output / "java-contracts.json").read_text(encoding="utf-8"))
        actual = json.loads((output / "native-contracts.json").read_text(encoding="utf-8"))
        # Canonical JSON keeps bool distinct from int; Python's plain equality would equate True with 1.
        differences = [key for key in expected.keys() | actual.keys()
                       if json.dumps(expected.get(key), sort_keys=True) != json.dumps(actual.get(key), sort_keys=True)]
        summary.update(status="passed" if not differences else "failed", differing_groups=sorted(differences),
                       source_revision=source_lock["source_revision"], comparison="complete JSON; ordered arrays")
        if differences:
            raise RuntimeError("Java/native contract mismatch: " + ", ".join(sorted(differences)))
        print("PASS: complete Java/native observations for all eight dependency scenario groups are identical.")
        return 0
    except (OSError, ValueError, RuntimeError, StopIteration) as error:
        summary["error"] = str(error)
        print(f"FAIL: {error}")
        return 1
    finally:
        summary["seconds"] = round(time.perf_counter() - started, 6)
        (output / "validation-summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    raise SystemExit(main())
