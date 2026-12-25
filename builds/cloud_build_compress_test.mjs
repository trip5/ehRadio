// Compress like the generator page does (deflate-raw, then base64url) so the validator's decoder is
// proven against the same bytes a browser produces. Usage: node cloud_build_compress_test.mjs OUT H INI
// Pins the cloud-build block codec to cloud_build.py; the Firmware line is ignored.
import { readFileSync, writeFileSync } from 'node:fs';

const [out, optionsPath, iniPath] = process.argv.slice(2);

async function compressBlock(text) {
  const stream = new Blob([text]).stream().pipeThrough(new CompressionStream('deflate-raw'));
  const buffer = await new Response(stream).arrayBuffer();
  return Buffer.from(buffer).toString('base64')
    .replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
}

const header = await compressBlock(readFileSync(optionsPath, 'utf8'));
const ini = await compressBlock(readFileSync(iniPath, 'utf8'));

writeFileSync(out, [
  'Firmware: https://trip5.github.io/ehRadio/myoptions/generator.html#~test',
  '',
  'MYOPTIONS_H_START/',
  '',
  header,
  '',
  '/MYOPTIONS_H_END',
  '',
  'PLATFORMIO_INI_START/',
  '',
  ini,
  '',
  '/PLATFORMIO_INI_END',
  '',
].join('\n'), 'utf8');
