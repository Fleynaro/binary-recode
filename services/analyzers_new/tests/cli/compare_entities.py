"""Compare complete canonical JSONL entity multisets without sampling acceptance.

Scratch SQLite stores comparison records only; it is not an analyzer Program DB
or application persistence adapter. Full JSON payloads protect against hash
collisions, duplicate counts are retained, and report samples never affect totals.
"""
from __future__ import annotations

import argparse
from contextlib import closing
import hashlib
import json
from pathlib import Path
import sqlite3
import tempfile
import time


def ingest(connection: sqlite3.Connection, path: Path, category: str, side: str) -> int:
    """Load every canonical entity while preserving multiplicity and complete field content.

    @param connection task-owned scratch database, not a program database.
    @param path one category's expected or actual JSONL stream.
    @param category exact category name, included in record identity.
    @param side trusted internal identifier, either expected or actual.
    @return total records, including duplicates.
    @raises ValueError for malformed records, unsupported side or a hash collision.
    """
    if side not in ("expected", "actual"):
        raise ValueError("Unknown comparison side.")
    count = 0
    with connection, path.open(encoding="utf-8") as stream:
        for number, line in enumerate(stream, 1):
            value = json.loads(line)
            if not isinstance(value, dict):
                raise ValueError(f"{path.name}:{number}: expected an entity object.")
            canonical = json.dumps(value, sort_keys=True, ensure_ascii=True, separators=(",", ":"))
            digest = hashlib.sha256(canonical.encode("utf-8")).hexdigest()
            old = connection.execute("SELECT payload FROM entities WHERE category=? AND digest=?", (category, digest)).fetchone()
            if old is not None and old[0] != canonical:
                raise ValueError("SHA-256 collision between unequal entity records; comparison cannot proceed.")
            # Only the validated internal side selects a column; entity values always use bind parameters.
            connection.execute(
                f"INSERT INTO entities(category,digest,payload,{side}) VALUES(?,?,?,1) "
                f"ON CONFLICT(category,digest) DO UPDATE SET {side}={side}+1", (category, digest, canonical))
            count += 1
    return count


def compare(expected: Path, actual: Path, connection: sqlite3.Connection) -> dict:
    """Compare every available category and require an identical inventory-file set.

    @param expected completed oracle phase directory.
    @param actual native or control phase directory in the same canonical schema.
    @param connection empty task-owned scratch database.
    @return complete difference totals and at most ten explanatory records per category.
    """
    expected_files = {path.stem: path for path in expected.glob("*.jsonl")}
    actual_files = {path.stem: path for path in actual.glob("*.jsonl")}
    if not expected_files or expected_files.keys() != actual_files.keys():
        raise ValueError("Entity category files differ or are empty: expected=" + str(sorted(expected_files)) +
                         "; actual=" + str(sorted(actual_files)))
    connection.execute("CREATE TABLE entities(category TEXT, digest TEXT, payload TEXT NOT NULL, "
                       "expected INTEGER NOT NULL DEFAULT 0, actual INTEGER NOT NULL DEFAULT 0, "
                       "PRIMARY KEY(category,digest)) WITHOUT ROWID")
    result = {"status": "matched", "categories": {}}
    for category in sorted(expected_files):
        print(f"Comparing all {category} records", flush=True)
        expected_count = ingest(connection, expected_files[category], category, "expected")
        actual_count = ingest(connection, actual_files[category], category, "actual")
        missing, unexpected = connection.execute(
            "SELECT COALESCE(SUM(MAX(expected-actual,0)),0), COALESCE(SUM(MAX(actual-expected,0)),0) "
            "FROM entities WHERE category=?", (category,)).fetchone()
        samples = [{"expected_multiplicity": row[0], "actual_multiplicity": row[1], "entity": json.loads(row[2])}
                   for row in connection.execute(
                       "SELECT expected,actual,payload FROM entities WHERE category=? AND expected!=actual "
                       "ORDER BY digest LIMIT 10", (category,))]
        result["categories"][category] = {"expected_count": expected_count, "actual_count": actual_count,
                                          "missing": missing, "unexpected": unexpected, "samples": samples}
        if missing or unexpected:
            result["status"] = "different"
        # Release this complete category after recording its totals; acceptance never depends on samples.
        with connection:
            connection.execute("DELETE FROM entities WHERE category=?", (category,))
    return result


def main() -> int:
    """Write a complete equality/difference verdict and fail on any omitted category or changed entity.

    @return zero for full multiset equality, one for differences, or two for an invalid/incomplete comparison.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--expected", required=True, type=Path)
    parser.add_argument("--actual", required=True, type=Path)
    parser.add_argument("--report", required=True, type=Path)
    arguments = parser.parse_args()
    arguments.report.parent.mkdir(parents=True, exist_ok=True)
    started = time.perf_counter()
    result = {"status": "failed"}
    try:
        # TemporaryDirectory confines scratch files to the requested build-tree report directory.
        with tempfile.TemporaryDirectory(prefix="entity_compare_", dir=arguments.report.parent) as scratch:
            # sqlite3's context manager commits/rolls back but does not close the handle; close before Windows cleanup.
            with closing(sqlite3.connect(str(Path(scratch) / "entities.sqlite"))) as connection:
                result = compare(arguments.expected, arguments.actual, connection)
        print("Entity comparison: " + result["status"])
        return 0 if result["status"] == "matched" else 1
    except (OSError, ValueError, sqlite3.Error) as error:
        result.update(status="failed", error=str(error))
        print("Invalid entity comparison: " + str(error))
        return 2
    finally:
        result["seconds"] = round(time.perf_counter() - started, 6)
        result["comparison_scope"] = "Complete exported JSON fields and duplicate counts; file ordering ignored; JSON array ordering preserved."
        arguments.report.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    raise SystemExit(main())
