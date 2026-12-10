# Global DFG and Class Recovery porting specification

## Task Statement

Study Global DFG and Class Recovery on `re/worker-20261113-new`, including automated tests and generated reports. Publish one detailed technical specification in English Markdown under `docs/` on `main`. Describe the complete feature in text, with frequent Mermaid diagrams, so that agents can implement it in another language with only this document. Focus on the behavior needed for a port and avoid unnecessary implementation minutiae.

## Execution Timeline

- 2026-12-10 21:03 UTC (approximate start from workspace initialization). Resolved both refs. Pinned [the worker revision](https://github.com/Fleynaro/binary-recode/tree/3e65137a80cdef52727a3e3a7febe0ca98a9efa2).
- 21:05 UTC. Retrieved the contracts, implementations and tests. Split the review into DFG, semantic discovery, type/storage and runtime/verification work.
- 21:06–21:10 UTC. Collected the report trees, checked their diagrams, indexed test declarations and extracted the public value contracts.
- 21:10–21:19 UTC. Wrote algorithm chapters, runtime behavior, examples, the test-only analyzer and the regression index. Compared assumptions against actual code and fixture output.
- 21:19–21:25 UTC. Assembled one document, checked links, structure, diagrams, method coverage and paired report totals. Refreshed the destination head for a non-forced publication.

## Implementation Details

The [porting specification](../docs/GLOBAL_DFG_AND_CLASS_RECOVERY.md) records behavior from the worker commit. The explicit destination takes precedence over the general convention for module documentation. Public records use a compact language-neutral notation. Per-scenario expected counts remain separate from the explanation of how to obtain them. Source links use the fixed revision because the target tree differs. No source, build, baseline, data or public contract changed.

## Problems and Resolutions

- The workspace lacked a Git checkout. The initial status probe returned exit 128 in under a second. The connector rejected escaped slashes in Git ref paths. Literal branch paths resolved both heads. Source files were obtained through the GitHub connector and checked against the tree sizes.
- A first local schema extraction pattern backtracked excessively. Bounded its indentation match and regenerated the appendix from the corrected extractor. Rechecked method names independently. A Markdown parser import was unavailable in Python, so the review used the installed Node parser.
- A draft placeholder check rejected the legitimate MSVC name terminator. Restricted that check to actual template keys. Corrected entity escaping in the condensed cases. The first validator invocation against an absent output directory failed before parsing. Both subsequent document parses passed.
- The destination advanced independently. Based the documentation-only tree on the refreshed head. The worker revision stayed fixed.

## Validation

- Static corpus pass over both service trees, including all reports. Counted 266 standalone DFG cases, four test-only recovery cases and 354 production service test declarations. Verified the 203 semantic report stems have corresponding raw reports. Checked state and all four aggregate counts for each semantic row. Verified all 45 DFG and 29 semantic virtual method declarations by name.
- In the worker snapshot's `services/class-recovery/tests/mermaid_validation` directory, ran `npm ci --ignore-scripts --no-audit --no-fund --fetch-retries=0 --fetch-timeout=15000` once. From the source root the equivalent validation command was `node services/class-recovery/tests/mermaid_validation/validate_mermaid_reports.mjs services/class-recovery/tests/reports services/global_dfg/tests/reports services/global_dfg/tests/simple_class_recovery/reports`. It accepted 3,741 diagrams across 497 reports.
- Applied the same validator to the new document alone. All 28 diagrams parsed. A temporary GFM/DOM check found 19 valid internal links, 35 pinned GitHub destinations, 44 tables, 517 body rows and 52 code fences. Validated table widths, one document title, clean English text, and source link paths against the worker tree. Compared `git hash-object docs/GLOBAL_DFG_AND_CLASS_RECOVERY.md` with the GitHub blob ID.
- Skipped compilation and native GoogleTest execution. This change documents a separate snapshot, the inspection environment is Linux and the service targets use Windows libraries. The checked-in results are reference evidence only. Parsing diagrams does not verify their final graphical layout in every viewer.

## Performance and Process Reflection

Approximately 22 minutes elapsed through publication preparation, estimated from UTC timestamps. Investigation, data collection and cross-checks took about 7 minutes, drafting and assembly about 12 minutes and verification about 3 minutes, with overlap between parallel chapters. One dependency install took 12 seconds. One full report grammar pass took 19.7 seconds. Two successful focused document grammar passes took 1.2 and 1.1 seconds, the latter after final text cleanup. One failed pre-assembly invocation took 1.4 seconds. The final GFM/DOM pass took 1.3 seconds. No native builds or test binaries ran. The initial extraction delay overlapped other work and added less than a minute of direct intervention. Repeated narrow checks replaced a second full corpus run because no fixture was edited. Separate chapter files avoided concurrent edits. A reusable contract inventory and report-pair checker would shorten future updates.

## Final Outcome

One cross-language specification with 19 numbered sections and a pinned audit trail, plus this execution record. The only intended changes on `main` are these two Markdown files. Interoperability of a future port remains to be tested against actual readers and writers.
