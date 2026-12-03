import { build } from 'esbuild';
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = dirname(fileURLToPath(import.meta.url));
const read = (name) => readFileSync(join(root, name), 'utf8');

mkdirSync(join(root, 'dist'), { recursive: true });

// The client script is served verbatim, so it must not be bundled with the Worker.
writeFileSync(
  join(root, 'src', 'generated-assets.js'),
  [
    `export const HTML = ${JSON.stringify(read('src/index.html'))};`,
    `export const CSS = ${JSON.stringify(read('src/style.css'))};`,
    `export const APP = ${JSON.stringify(read('src/app.js'))};`,
    '',
  ].join('\n'),
  'utf8',
);

await build({
  entryPoints: [join(root, 'src', 'worker.js')],
  outfile: join(root, 'dist', 'worker.js'),
  bundle: true,
  format: 'esm',
  platform: 'neutral',
  target: 'es2022',
  legalComments: 'none',
  logLevel: 'info',
});

console.log('Built webflash/dist/worker.js');
