#!/usr/bin/env node
/* Inicia o Node-RED com as configurações do projeto (node-red/settings/settings.js). */
const fs = require('fs'), path = require('path'), { spawn } = require('child_process');
const raiz = path.resolve(__dirname, '..');
const runtime = path.join(raiz, 'node-red', 'runtime');
const redjs = path.join(runtime, 'node_modules', 'node-red', 'red.js');
if (!fs.existsSync(redjs)) { console.error('Node-RED não instalado. Rode primeiro:  npm run setup'); process.exit(1); }
if (!fs.existsSync(path.join(raiz, '.env'))) {
  console.error('Arquivo .env não encontrado. Rode  npm run setup  (ele cria o .env a partir do .env.example).'); process.exit(1);
}
const args = [redjs, '-u', runtime, '-s', path.join(raiz, 'node-red', 'settings', 'settings.js')];
const p = spawn(process.execPath, args, { stdio: 'inherit' });
['SIGINT', 'SIGTERM'].forEach(s => process.on(s, () => p.kill(s)));
p.on('exit', c => process.exit(c === null ? 0 : c));
