import { chmodSync, existsSync, mkdirSync, readFileSync, renameSync, writeFileSync } from 'node:fs';
import { dirname } from 'node:path';

const grafanaUrl = process.env.GRAFANA_API_URL;
const adminPassword = process.env.GRAFANA_ADMIN_PASSWORD;
const tokenFile = process.env.GRAFANA_TOKEN_FILE ?? '/secrets/grafana-mcp-token';
const serviceAccountName = 'ReCode MCP Viewer';

/** Sends one Grafana API request and returns parsed JSON without echoing credentials or tokens. */
async function grafanaRequest(path, { method = 'GET', body, bearerToken } = {}) {
  const headers = new Headers({ accept: 'application/json' });
  if (body !== undefined) headers.set('content-type', 'application/json');
  if (bearerToken !== undefined) headers.set('authorization', `Bearer ${bearerToken}`);
  else headers.set('authorization', `Basic ${Buffer.from(`admin:${adminPassword}`).toString('base64')}`);
  const response = await fetch(`${grafanaUrl}${path}`, {
    method,
    headers,
    body: body === undefined ? undefined : JSON.stringify(body),
    signal: AbortSignal.timeout(10_000),
  });
  if (!response.ok) throw new Error(`Grafana API request failed with HTTP ${response.status}`);
  return response.status === 204 ? {} : response.json();
}

/** Reuses a persisted Viewer token when possible, otherwise creates and stores a replacement. */
async function provisionViewerToken() {
  if (grafanaUrl === undefined || adminPassword === undefined || adminPassword.length === 0)
    throw new Error('GRAFANA_API_URL and GRAFANA_ADMIN_PASSWORD are required for the local token bootstrap');

  if (existsSync(tokenFile)) {
    const currentToken = readFileSync(tokenFile, 'utf8').trim();
    if (currentToken.length > 0) {
      try {
        await grafanaRequest('/api/user', { bearerToken: currentToken });
        console.info('Grafana MCP Viewer token is already provisioned');
        return;
      } catch {
        // Recreate the token after a Grafana data reset or an explicit token revocation.
      }
    }
  }

  const query = encodeURIComponent(serviceAccountName);
  const search = await grafanaRequest(`/api/serviceaccounts/search?query=${query}&perpage=100`);
  const existing = search.serviceAccounts?.find((account) => account.name === serviceAccountName);
  if (existing !== undefined && existing.role !== 'Viewer')
    throw new Error('The existing ReCode MCP service account is not a Viewer; refusing to reuse elevated access');
  const account = existing ?? await grafanaRequest('/api/serviceaccounts', {
    method: 'POST',
    body: { name: serviceAccountName, role: 'Viewer', isDisabled: false },
  });
  const token = await grafanaRequest(`/api/serviceaccounts/${account.id}/tokens`, {
    method: 'POST',
    body: { name: `recode-mcp-${Date.now()}`, secondsToLive: 0 },
  });
  if (typeof token.key !== 'string' || token.key.length === 0)
    throw new Error('Grafana did not return a service-account token');

  mkdirSync(dirname(tokenFile), { recursive: true });
  const temporaryFile = `${tokenFile}.${process.pid}.tmp`;
  writeFileSync(temporaryFile, `${token.key}\n`, { encoding: 'utf8', mode: 0o600 });
  renameSync(temporaryFile, tokenFile);
  chmodSync(tokenFile, 0o600);
  console.info('Created a Grafana Viewer service account for read-only MCP queries');
}

await provisionViewerToken();
