// Exercise the doctor against local stdio servers with deterministic lifecycle behavior.
// [TESTED: 2026-12-06 · fixture red before the fix and green after it · testcases/reports/2026-12-06_doctor_mcp.md]
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { mcpToolCount } from '../tools/mcp-probe.mjs';

// This peer delays initialization, checks message ordering and replies only while stdin is open.
const peer = `
  const {createInterface} = require('node:readline');
  const lines = createInterface({input: process.stdin});
  const send = (id, result) => console.log(JSON.stringify({jsonrpc:'2.0', id, result}));
  const mode = process.argv[1];
  let state = 'new';
  let closed = false;
  lines.on('close', () => { closed = true; });
  const initialized = id => {
    state = 'initialized';
    send(id, {protocolVersion:'2025-06-18', capabilities:{tools:{}}});
  };
  lines.on('line', line => {
    const message = JSON.parse(line);
    if (state === 'new' && message.method === 'initialize') {
      state = 'waiting';
      if (mode === 'ping') {
        state = 'ping';
        console.log(JSON.stringify({jsonrpc:'2.0', id:message.id, method:'ping'}));
      } else {
        setTimeout(() => initialized(message.id), 50);
      }
    } else if (state === 'ping' && message.id === 1 && message.result && Object.keys(message.result).length === 0) {
      initialized(message.id);
    } else if (state === 'initialized' && message.method === 'notifications/initialized') {
      state = 'ready';
    } else if (state === 'ready' && message.method === 'tools/list') {
      if (mode === 'exit') process.exit(0);
      if (mode === 'timeout') return;
      setTimeout(() => {
        if (!closed) send(message.id, mode === 'malformed' ? {} : {tools:[{name:'fixture'}]});
        if (mode === 'shutdown') setInterval(() => {}, 1000);
      }, 50);
    } else {
      process.exit(3);
    }
  });
`;

const probe = (mode, timeoutMs = 5000) => mcpToolCount(process.execPath, ['-e', peer, mode], {}, timeoutMs);

test('doctor waits for initialize and reads tools before closing stdin', async () => {
  assert.deepEqual(await probe('success'), { ok: true, line: 'MCP: 1 tools' });
});

test('doctor reports a successful child exit without a tools response', async () => {
  assert.deepEqual(await probe('exit'), { ok: false, line: 'no tools/list answer (exit 0)' });
});

test('doctor rejects a tools response without an array', async () => {
  assert.deepEqual(await probe('malformed'), { ok: false, line: 'invalid tools/list answer' });
});

test('doctor terminates a stalled handshake after its deadline', async () => {
  assert.deepEqual(await probe('timeout', 1000), { ok: false, line: 'MCP handshake timed out' });
});

test('doctor distinguishes a completed handshake from a stalled shutdown', async () => {
  assert.deepEqual(await probe('shutdown', 1000), { ok: false, line: 'MCP shutdown timed out' });
});

test('doctor answers a server ping even when its ID matches the pending request', async () => {
  assert.deepEqual(await probe('ping'), { ok: true, line: 'MCP: 1 tools' });
});
