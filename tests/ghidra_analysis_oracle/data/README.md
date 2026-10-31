# Generated Source and Ghidra Comparator

[`compare_decompilation.py`](compare_decompilation.py) compares each generated
C++ function with the corresponding Ghidra C function extracted from a
`FUN_<address>.md` report. It is binary-agnostic: give it any report tree and a
generated-source root using the layout described below. The report directory is
required, so the tool never silently selects a dataset for one particular
binary.

The comparator removes comments, preprocessor lines, and irrelevant signature
differences, then maps common sized integer aliases (`uint1`, `int4`,
`undefined8`, `uint32_t`, and related names) to shared width/sign tokens. It
normalizes parameter and compiler-temporary names for structural scoring while
reporting local-name identity separately. Additional memory-layout and thunk
normalizations are applied only when evidence in both sources supports them.
Uncertain cases are left intact. The score is a source-shape signal, not proof
of behavioral equivalence; inspect low-scoring diffs before changing a
decompiler.

## Input layout

- `--reports-root` may contain reports directly or in subdirectories. Reports
  are found recursively by their `FUN_<hex-address>.md` basename. Each report
  must contain a `## Decompiled C` section with a fenced C/C++ body.
- `--source-root` contains generated functions at
  `functions/FUN_<hex-address>/FUN_<hex-address>.cpp`.
- Addresses are matched case-insensitively, with or without a `0x` prefix.

The generated-source layout follows ReCode's per-function publication format.
To compare another tool's output, place or export its functions into this
layout; the executable name and report subdirectory do not affect comparison.

## Usage

Compare one function and print its diff:

```powershell
python tests/ghidra_analysis_oracle/data/compare_decompilation.py `
  --reports-root C:\analysis\sample\reports `
  --source-root C:\analysis\sample\generated `
  --address 0x140001938
```

Score every matching function, stream one JSON object per report to JSONL, and
show the lowest-scoring candidates:

```powershell
python tests/ghidra_analysis_oracle/data/compare_decompilation.py `
  --reports-root C:\analysis\sample\reports `
  --source-root C:\analysis\sample\generated `
  --top 250 --show-diff 10 `
  --output-jsonl build\sample-comparison.jsonl
```

For a bounded list of suspicious addresses, use `--addresses-file`. Add
`--precise` to use full token-sequence alignment instead of the fast shingle
score; precise mode requires a single address or an address list because it can
be slow for long functions.

## Scores and statuses

- The primary similarity percentage combines normalized token-order structure
  (80%) with control-flow and operator similarity (20%). The fast full scan
  uses weighted two-token and three-token shingles; precise mode uses full
  token-sequence alignment.
- JSONL also records logic/operator, token-multiset, and local-name identity
  scores, token counts, comparison mode, and a status for each report.
- Missing generated functions, missing Ghidra C, oracle decompilation failures,
  unrecovered control flow, and expanded thunks are classified separately;
  they do not receive an ordinary similarity score.
- The scanner indexes only generated-source basenames, reads one report/source
  pair at a time, and streams JSONL output. Its working memory therefore grows
  with the set of published function names and the configured top-score list,
  not with all function bodies.

Focused regression tests are in
[`test_compare_decompilation.py`](test_compare_decompilation.py). Run them with:

```powershell
python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py
```
