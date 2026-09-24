import { randomBytes } from 'node:crypto';
import { existsSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const repositoryRoot = resolve(dirname(fileURLToPath(import.meta.url)), '..');
const environmentFile = resolve(repositoryRoot, '.env');

/** Creates an ignored local Grafana password file without printing or replacing user credentials. */
function prepareEnvironmentFile() {
  if (existsSync(environmentFile)) {
    const contents = readFileSync(environmentFile, 'utf8');
    if (!/^\s*GRAFANA_ADMIN_PASSWORD\s*=.+$/m.test(contents))
      throw new Error('The existing .env is preserved; add a non-empty GRAFANA_ADMIN_PASSWORD entry manually.');
    console.info('Existing repository .env already contains GRAFANA_ADMIN_PASSWORD; it was not changed.');
    return;
  }

  const password = randomBytes(32).toString('base64url');
  writeFileSync(environmentFile, `GRAFANA_ADMIN_PASSWORD=${password}\nGRAFANA_PORT=3001\n`, {
    encoding: 'utf8',
    flag: 'wx',
    mode: 0o600,
  });
  console.info('Created an ignored repository .env with a random local-only Grafana admin password.');
}

prepareEnvironmentFile();
