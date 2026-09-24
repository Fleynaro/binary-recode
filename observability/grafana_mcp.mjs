import { readFileSync } from 'node:fs';
import { spawn } from 'node:child_process';
import { resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const tokenPath = fileURLToPath(new URL('./.secrets/grafana-mcp-token', import.meta.url));
const repositoryRoot = resolve(fileURLToPath(new URL('.', import.meta.url)), '..');

/** Resolves the MCP URL from process settings or the ignored Compose environment file. */
function grafanaUrl() {
  if (process.env.GRAFANA_URL !== undefined) return process.env.GRAFANA_URL;
  const environmentPath = resolve(repositoryRoot, '.env');
  try {
    const environmentFile = readFileSync(environmentPath, 'utf8');
    const configuredPort = environmentFile.match(/^\s*GRAFANA_PORT\s*=\s*(\d+)\s*$/m)?.[1];
    return `http://127.0.0.1:${configuredPort ?? '3001'}`;
  } catch {
    return `http://127.0.0.1:${process.env.GRAFANA_PORT ?? '3001'}`;
  }
}

/** Starts the pinned official Grafana MCP server with only read-only datasource/query tools enabled. */
function startGrafanaMcp() {
  const token = readFileSync(tokenPath, 'utf8').trim();
  const targetUrl = grafanaUrl();
  if (token.length === 0) throw new Error('The local Grafana MCP Viewer token file is empty');
  if (targetUrl.length === 0) throw new Error('GRAFANA_URL must not be empty');

  const args = [
    '--from', 'mcp-grafana==1.5.1',
    'mcp-grafana',
    '--enabled-tools', 'datasource,dashboard,loki,tempo',
    '--disable-write',
    '--disable-api',
    '--loki-guardrail-mode', 'enforce',
    '--loki-guardrail-max-range', '24h',
    '--loki-guardrail-max-bytes', '1073741824',
    '--usage-stats', 'disabled',
  ];
  const server = spawn('uvx', args, {
    stdio: 'inherit',
    env: { ...process.env, GRAFANA_URL: targetUrl, GRAFANA_SERVICE_ACCOUNT_TOKEN: token },
  });
  server.once('error', (error) => {
    console.error(`Failed to start the Grafana MCP server: ${error.message}. Install uv/uvx and start the ReCode Compose stack.`);
    process.exitCode = 1;
  });
  server.once('exit', (code, signal) => {
    if (signal !== null) process.exitCode = 1;
    else process.exitCode = code ?? 1;
  });
}

try {
  startGrafanaMcp();
} catch (error) {
  console.error(`Grafana MCP is not ready: ${error instanceof Error ? error.message : String(error)}. Run docker compose --env-file .env -f observability/compose.yaml up -d first.`);
  process.exitCode = 1;
}
