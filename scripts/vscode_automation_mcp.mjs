import { spawn, spawnSync } from "node:child_process";
import { existsSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const backendRoot = resolve(dirname(fileURLToPath(import.meta.url)), "..");

/** Resolves the paired frontend through the repository's supported multi-workspace path script. */
function resolveFrontendRoot() {
  const result = spawnSync(
    "cmd.exe",
    ["/d", "/c", "scripts\\show_project_paths.bat"],
    {
      cwd: backendRoot,
      encoding: "utf8",
      windowsHide: true,
    },
  );
  if (result.error) throw result.error;
  if (result.status !== 0) {
    throw new Error(
      `Could not locate the paired VS Code checkout. Run scripts\\setup_multi_workspace.bat first. ${result.stdout}${result.stderr}`,
    );
  }
  const match = /^Frontend:\s*(.+)$/im.exec(result.stdout);
  const frontendRoot = match?.[1]?.trim();
  if (!frontendRoot || !existsSync(join(frontendRoot, "package.json"))) {
    throw new Error(
      "The workspace path script did not return an initialized frontend checkout.",
    );
  }
  return resolve(frontendRoot);
}

/** Starts one project-local MCP executable with stdio preserved for Kilo's JSON-RPC transport. */
function main() {
  const serverName = process.argv[2];
  if (!["wdio", "workbench"].includes(serverName)) {
    throw new Error(
      'Select the frontend MCP server as either "wdio" or "workbench".',
    );
  }
  const frontendRoot = resolveFrontendRoot();
  const entryPoint =
    serverName === "wdio"
      ? join(frontendRoot, "node_modules", "@wdio", "mcp", "lib", "server.js")
      : join(frontendRoot, "tools", "automation-workbench-mcp.mjs");
  if (!existsSync(entryPoint)) {
    throw new Error(
      `The frontend ${serverName} MCP entry point is missing: ${entryPoint}. Run pnpm install.`,
    );
  }

  const child = spawn(process.execPath, [entryPoint], {
    cwd: frontendRoot,
    stdio: "inherit",
    windowsHide: true,
  });
  /** Sends Kilo's shutdown signal to the frontend MCP server if it is still running. */
  const forwardSignal = (signal) => {
    if (child.exitCode === null && child.signalCode === null)
      child.kill(signal);
  };
  /** Keeps Kilo's stdio shutdown from orphaning the frontend MCP child. */
  process.once("SIGINT", () => forwardSignal("SIGINT"));
  /** Forwards normal process termination to the owned MCP child. */
  process.once("SIGTERM", () => forwardSignal("SIGTERM"));
  /** Reports child startup errors through stderr while retaining a failing exit code. */
  child.once("error", (error) => {
    console.error(
      `Could not start the frontend ${serverName} MCP server: ${error.message}`,
    );
    process.exitCode = 1;
  });
  /** Returns the frontend MCP server's exit status to the Kilo-launched process. */
  child.once("exit", (code, signal) => {
    process.exitCode = code ?? (signal === "SIGINT" ? 130 : 1);
  });
}

try {
  main();
} catch (error) {
  console.error(
    `VS Code automation MCP startup failed: ${error instanceof Error ? error.message : String(error)}`,
  );
  process.exitCode = 1;
}
