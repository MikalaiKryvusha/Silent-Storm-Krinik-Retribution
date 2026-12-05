// Keep the MCP stdio connection alive until initialization and tool discovery finish.
// [TESTED: 2026-12-06 · all four installed MCP servers · testcases/reports/2026-12-06_doctor_mcp.md]
import { spawn } from 'node:child_process';
import { createInterface } from 'node:readline';

const failed = line => ({ ok: false, line });

export function mcpToolCount(cmd, args, env, timeoutMs = 90_000) {
  return new Promise(resolve => {
    const deadline = AbortSignal.timeout(timeoutMs);
    const child = spawn(cmd, args, {
      env: { ...process.env, ...env },
      stdio: ['pipe', 'pipe', 'ignore'],
      windowsHide: true,
      signal: deadline,
      killSignal: 'SIGKILL',
    });
    const lines = createInterface({ input: child.stdout, crlfDelay: Infinity });
    let responseId = 1;
    let result;

    function finish(output) {
      if (result) return;
      result = output;
      child.stdin.end();
    }

    function send(message) {
      child.stdin.write(`${JSON.stringify({ jsonrpc: '2.0', ...message })}\n`);
    }

    child.once('error', error => finish(failed(`MCP subprocess: ${error.code || error.message}`)));
    child.stdin.on('error', error => {
      if (error.code !== 'EPIPE') finish(failed(`MCP stdin: ${error.code || error.message}`));
    });
    lines.on('error', error => finish(failed(`MCP stdout: ${error.code || error.message}`)));
    child.once('close', (code, signal) => {
      lines.close();
      if (deadline.aborted) {
        resolve(failed(result?.ok ? 'MCP shutdown timed out' : 'MCP handshake timed out'));
        return;
      }
      resolve(result ?? failed(`no tools/list answer (${signal || `exit ${code}`})`));
    });

    lines.on('line', line => {
      if (result) return;
      let message;
      try { message = JSON.parse(line); } catch { return; }
      if (message?.jsonrpc !== '2.0') return;
      if (typeof message.method === 'string') {
        // Server requests use their own IDs and may overlap with ours.
        if (message.method === 'ping' && (typeof message.id === 'number' || typeof message.id === 'string')) {
          send({ id: message.id, result: {} });
        }
        return;
      }
      if (message.id !== responseId) return;

      if (responseId === 1) {
        if (typeof message.result?.protocolVersion !== 'string') {
          finish(failed('invalid initialize answer'));
          return;
        }
        responseId = 2;
        send({ method: 'notifications/initialized' });
        send({ id: 2, method: 'tools/list' });
        return;
      }

      const tools = message.result?.tools;
      finish(Array.isArray(tools) ? { ok: true, line: `MCP: ${tools.length} tools` }
        : failed('invalid tools/list answer'));
    });

    send({ id: 1, method: 'initialize', params: {
      protocolVersion: '2025-06-18', capabilities: {}, clientInfo: { name: 'kr-doctor', version: '0' },
    } });
  });
}
