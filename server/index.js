const express = require('express');
const cors = require('cors');
const path = require('path');
const fs = require('fs');
const { spawn } = require('child_process');
const { registerAuthRoutes } = require('./auth');

const app = express();
const PORT = process.env.PORT || 3001;

app.use(cors());
app.use(express.json({ limit: '1mb' }));
registerAuthRoutes(app);

const C_ENGINE_DIR = path.resolve(__dirname, '..', 'c_engine');
const BIN_DIR = path.join(C_ENGINE_DIR, 'bin');
const IS_WIN = process.platform === 'win32';

const MODULES = {
  co1_stack_queue: {
    bin: IS_WIN ? 'co1_stack_queue.exe' : 'co1_stack_queue',
    cFile: 'co1_stack_queue.c',
    hFile: 'co1_stack_queue.h',
    allowedOps: new Set([
      'queue_ops',
      'schedule',
      'stack_ops',
      'reverse',
      'delimiters',
      'infix_postfix',
      'postfix_eval'
    ])
  },
  co2_linked_list: {
    bin: IS_WIN ? 'co2_linked_list.exe' : 'co2_linked_list',
    cFile: 'co2_linked_list.c',
    hFile: 'co2_linked_list.h',
    allowedOps: new Set(['sll', 'poly'])
  },
  co3_tree_graph: {
    bin: IS_WIN ? 'co3_tree_graph.exe' : 'co3_tree_graph',
    cFile: 'co3_tree_graph.c',
    hFile: 'co3_tree_graph.h',
    allowedOps: new Set(['bst', 'graph'])
  },
  co4_search_sort: {
    bin: IS_WIN ? 'co4_search_sort.exe' : 'co4_search_sort',
    cFile: 'co4_search_sort.c',
    hFile: 'co4_search_sort.h',
    allowedOps: new Set(['search', 'sort', 'benchmark'])
  }
};

function buildPayload(params) {
  if (!params || typeof params !== 'object') return '';
  const lines = [];
  for (const [k, v] of Object.entries(params)) {
    if (v === undefined || v === null) continue;
    if (!/^[a-zA-Z0-9_]+$/.test(k)) continue;
    const cleanVal = String(v).replace(/[\r\n]+/g, ' ');
    lines.push(`${k}=${cleanVal}`);
  }
  return lines.join('\n');
}

function runCBinary(binPath, op, payloadStr) {
  return new Promise((resolve, reject) => {
    const child = spawn(binPath, ['--op', op, '--stdin'], {
      windowsHide: true
    });

    let stdout = '';
    let stderr = '';
    const timer = setTimeout(() => {
      child.kill();
      reject(new Error('C binary execution timed out (15s limit)'));
    }, 15000);

    child.stdout.on('data', (chunk) => {
      stdout += chunk.toString('utf8');
    });

    child.stderr.on('data', (chunk) => {
      stderr += chunk.toString('utf8');
    });

    child.on('error', (err) => {
      clearTimeout(timer);
      reject(err);
    });

    child.on('close', (code) => {
      clearTimeout(timer);
      if (code !== 0) {
        return reject(new Error(`C process exited with code ${code}: ${stderr || stdout}`));
      }
      try {
        const parsed = JSON.parse(stdout);
        resolve(parsed);
      } catch (e) {
        reject(new Error(`Invalid JSON from C binary: ${e.message}\nOutput: ${stdout.slice(0, 400)}`));
      }
    });

    child.stdin.write(payloadStr);
    child.stdin.end();
  });
}

app.get('/api/health', (_req, res) => {
  const binaries = {};
  let allReady = true;
  for (const [name, cfg] of Object.entries(MODULES)) {
    const exists = fs.existsSync(path.join(BIN_DIR, cfg.bin));
    binaries[name] = exists;
    if (!exists) allReady = false;
  }
  res.json({ ok: allReady, platform: process.platform, binaries });
});

const LAB_PROGRAMS = {
  co1_queues_scheduling: 'co1_queues_scheduling.c',
  co1_stack_apps: 'co1_stack_apps.c',
  co2_singly_linked_list: 'co2_singly_linked_list.c',
  co2_poly_doubly_list: 'co2_poly_doubly_list.c',
  co3_bst: 'co3_bst.c',
  co3_graph: 'co3_graph.c',
  co4_search: 'co4_search.c',
  co4_sort: 'co4_sort.c'
};

app.get('/api/lab-source/:topic', (req, res) => {
  const fileName = LAB_PROGRAMS[req.params.topic];
  if (!fileName) {
    return res.status(404).json({ error: 'Unknown lab topic' });
  }
  try {
    const filePath = path.join(C_ENGINE_DIR, 'lab_programs', fileName);
    const source = fs.readFileSync(filePath, 'utf8');
    res.json({
      topic: req.params.topic,
      fileName,
      source,
      lineCount: source.split(/\r?\n/).length
    });
  } catch (err) {
    res.status(500).json({ error: err.message });
  }
});

app.get('/api/source/:module', (req, res) => {
  const mod = MODULES[req.params.module];
  if (!mod) {
    return res.status(404).json({ error: 'Unknown module' });
  }
  try {
    const cPath = path.join(C_ENGINE_DIR, mod.cFile);
    const hPath = path.join(C_ENGINE_DIR, mod.hFile);
    const source = fs.readFileSync(cPath, 'utf8');
    const header = fs.readFileSync(hPath, 'utf8');
    res.json({
      module: req.params.module,
      cFile: mod.cFile,
      hFile: mod.hFile,
      source,
      header,
      lineCount: source.split(/\r?\n/).length
    });
  } catch (err) {
    res.status(500).json({ error: err.message });
  }
});

app.post('/api/run/:module', async (req, res) => {
  const modName = req.params.module;
  const mod = MODULES[modName];
  if (!mod) {
    return res.status(404).json({ error: `Unknown C module: ${modName}` });
  }

  const { op, params } = req.body || {};
  if (!op || !mod.allowedOps.has(op)) {
    return res.status(400).json({
      error: `Invalid operation '${op}' for module ${modName}`,
      allowedOps: Array.from(mod.allowedOps)
    });
  }

  const binPath = path.join(BIN_DIR, mod.bin);
  if (!fs.existsSync(binPath)) {
    return res.status(503).json({
      error: `Compiled C binary not found at ${binPath}. Run c_engine/build.bat (Windows) or make (Linux/macOS).`
    });
  }

  try {
    const payloadStr = buildPayload(params);
    const result = await runCBinary(binPath, op, payloadStr);
    res.json(result);
  } catch (err) {
    res.status(500).json({ error: err.message });
  }
});

app.get('/favicon.ico', (_req, res) => {
  res.status(204).end();
});

const distDir = path.resolve(__dirname, '..', 'frontend', 'dist');
if (fs.existsSync(distDir)) {
  app.use(express.static(distDir));
  app.get('*', (_req, res) => {
    res.sendFile(path.join(distDir, 'index.html'));
  });
}

app.use((err, _req, res, _next) => {
  console.error('[Server Error]', err);
  if (!res.headersSent) {
    res.status(500).json({ error: err?.message || 'Internal server error' });
  }
});

app.listen(PORT, '0.0.0.0', () => {
  console.log(`[DSA Studio API Bridge] Listening on http://localhost:${PORT}`);
  console.log(`[DSA Studio API Bridge] C Engine Binaries: ${BIN_DIR}`);
});
