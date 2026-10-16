// Module purpose: This test-only script runs Mermaid's own syntax parser over report code fences so a Markdown
// snapshot cannot pass while its diagrams fail to render in a Mermaid-compatible viewer.
import { readdir, readFile } from "node:fs/promises";
import path from "node:path";
import process from "node:process";
import { JSDOM } from "jsdom";

// Mermaid's sanitizer binds to the browser window at module initialization, so establish a
// standards-compatible DOM before loading Mermaid in this headless test process.
const dom = new JSDOM("<!doctype html><html><body></body></html>");
globalThis.window = dom.window;
globalThis.document = dom.window.document;
const { default: mermaid } = await import("mermaid");

/// Recursively finds Markdown files without following directory symlinks.
/// @param root Absolute or relative report directory selected by the CTest command.
/// @returns Sorted Markdown file paths contained under root.
/// @errors Propagates filesystem errors so missing report roots fail validation clearly.
async function markdownFiles(root) {
  const files = [];
  /// Visits one directory level and recurses only into real directories, avoiding symlink loops.
  /// @param directory Directory whose entries are appended to the result.
  /// @returns Resolves after every descendant directory has been visited.
  /// @errors Propagates directory read failures with their native path context.
  const visit = async (directory) => {
    const entries = await readdir(directory, { withFileTypes: true });
    entries.sort((left, right) => left.name.localeCompare(right.name));
    for (const entry of entries) {
      const candidate = path.join(directory, entry.name);
      if (entry.isDirectory()) {
        await visit(candidate);
      } else if (entry.isFile() && entry.name.toLowerCase().endsWith(".md")) {
        files.push(candidate);
      }
    }
  };
  await visit(root);
  return files;
}

/// Extracts complete Mermaid fences while preserving the diagram source for the parser.
/// @param markdown Full UTF-8 report content.
/// @returns Mermaid source strings in document order.
function extractMermaidBlocks(markdown) {
  const blocks = [];
  const fence = /^```mermaid[ \t]*\r?\n([\s\S]*?)^```[ \t]*\r?$/gim;
  for (const match of markdown.matchAll(fence)) {
    blocks.push(match[1]);
  }
  return blocks;
}

/// Parses every Mermaid fence beneath the requested report roots and reports all syntax failures.
/// @param roots Existing Markdown directories selected by CTest or the standalone command.
/// @returns Number of successfully parsed diagram blocks.
/// @errors Throws when a root is missing, no Mermaid blocks exist, or Mermaid rejects any block.
async function validateReports(roots) {
  if (roots.length === 0)
    throw new Error("Pass at least one generated or checked-in Markdown report directory.");

  mermaid.initialize({ startOnLoad: false, securityLevel: "strict" });
  const failures = [];
  let reportCount = 0;
  let diagramCount = 0;
  for (const root of roots) {
    const files = await markdownFiles(root);
    for (const file of files) {
      const source = await readFile(file, "utf8");
      const blocks = extractMermaidBlocks(source);
      if (blocks.length === 0)
        continue;
      reportCount += 1;
      for (let index = 0; index < blocks.length; index += 1) {
        diagramCount += 1;
        try {
          await mermaid.parse(blocks[index]);
        } catch (error) {
          const message = error instanceof Error ? error.message : String(error);
          failures.push(`${file} (diagram ${index + 1}): ${message}`);
        }
      }
    }
  }

  if (diagramCount === 0)
    throw new Error("No Mermaid fences were found under the supplied report roots.");
  for (const failure of failures)
    process.stderr.write(`Mermaid parse failure: ${failure}\n`);
  if (failures.length > 0)
    throw new Error(`${failures.length} of ${diagramCount} Mermaid diagrams failed parsing.`);
  process.stdout.write(`Parsed ${diagramCount} Mermaid diagrams across ${reportCount} Markdown reports.\n`);
  return diagramCount;
}

/// Converts validation failures into a nonzero test exit while retaining a concise actionable message.
/// @returns Resolves after successful validation; sets process.exitCode on failure.
async function main() {
  try {
    await validateReports(process.argv.slice(2));
  } catch (error) {
    const message = error instanceof Error ? error.message : String(error);
    process.stderr.write(`Mermaid report validation failed: ${message}\n`);
    process.exitCode = 1;
  }
}

await main();
