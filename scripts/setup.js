#!/usr/bin/env node
/* Prepara o Node-RED local: cria node-red/runtime (ignorado pelo Git), instala as dependências
 * fixadas e cria o .env a partir do .env.example se ainda não existir. Multiplataforma. */
const fs = require('fs'), path = require('path'), { spawnSync } = require('child_process');
const raiz = path.resolve(__dirname, '..');
const runtime = path.join(raiz, 'node-red', 'runtime');

if (parseInt(process.versions.node, 10) < 18) { console.error('Node.js 18 ou superior é necessário.'); process.exit(1); }

fs.mkdirSync(runtime, { recursive: true });
fs.copyFileSync(path.join(raiz, 'node-red', 'package.json'), path.join(runtime, 'package.json'));

const env = path.join(raiz, '.env');
if (!fs.existsSync(env)) {
  fs.copyFileSync(path.join(raiz, '.env.example'), env);
  console.log('Criado .env a partir de .env.example — EDITE-O com seus valores antes de iniciar.');
}

console.log('Instalando dependências do Node-RED (pode levar alguns minutos)...');
const r = spawnSync('npm', ['install', '--no-audit', '--no-fund'], { cwd: runtime, stdio: 'inherit', shell: true });
if (r.status !== 0) { console.error('npm install falhou.'); process.exit(r.status || 1); }
console.log('\nPronto. Próximo passo: edite o .env e rode:  npm start');
