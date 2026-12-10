// Play or render a local message with the project's installed Silero + Glass voice.
import { spawnSync } from 'node:child_process';
import { dirname, join, resolve } from 'node:path';
import { parseArgs } from 'node:util';
import { tools } from './toolchain.mjs';

const { values, positionals } = parseArgs({
  allowPositionals: true,
  options: {
    file: { type: 'string' },
    play: { type: 'boolean' },
    out: { type: 'string' },
    voice: { type: 'string' },
  },
});
const input = values.file ? ['--file', resolve(values.file)] : positionals;
if ((values.file ? positionals.length !== 0 : positionals.length !== 1) || (!values.play && !values.out)) {
  console.error('Usage: node tools/call-owner.mjs --file <phrase.txt> --play | --out <phrase.wav>');
  process.exit(2);
}

const args = ['-I', tools.voiceSay, ...input];
if (values.out) args.push('--out', resolve(values.out));
if (!values.play) args.push('--no-play');
const python = join(dirname(tools.voicePython), 'python.exe');
const run = spawnSync(python, args, { stdio: 'inherit', windowsHide: true });
if (run.error) console.error(run.error.message);
process.exitCode = run.status ?? 1;
