/*
 * Configurações do Node-RED — Casa Inteligente
 * ---------------------------------------------------------------------------
 * Usado por:  node red.js -u node-red/runtime -s node-red/settings/settings.js
 * (o script `npm start` já faz isso).
 *
 * Padrões SEGUROS:
 *   - escuta apenas em 127.0.0.1 (acesso só do próprio computador);
 *   - não permite instalar módulos npm a partir de nós "function";
 *   - todas as credenciais vêm de variáveis de ambiente / arquivo .env (não versionado).
 *
 * Variáveis opcionais (veja .env.example):
 *   NODE_RED_HOST, NODE_RED_PORT          endereço/porta de escuta
 *   NODE_RED_CREDENTIAL_SECRET            chave que criptografa flows_cred.json
 *   NODE_RED_ADMIN_USER / _PASSWORD_HASH  protege o EDITOR (hash bcrypt)
 *   DASHBOARD_USER / _PASSWORD_HASH       protege o DASHBOARD /ui (hash bcrypt)
 */
const fs = require('fs');
const path = require('path');

// ---- carrega .env (sem dependências). Variáveis já definidas no ambiente têm prioridade. ----
function carregarEnv(arquivo) {
  if (!fs.existsSync(arquivo)) return false;
  for (const linha of fs.readFileSync(arquivo, 'utf8').split(/\r?\n/)) {
    const m = linha.match(/^\s*(?:export\s+)?([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.*?)\s*$/);
    if (!m || linha.trim().startsWith('#')) continue;
    let valor = m[2];
    const q = valor[0];
    if (q === '"' || q === "'") {
      const fim = valor.indexOf(q, 1);               // até a aspa de fechamento; o resto (comentário) é ignorado
      valor = fim > 0 ? valor.slice(1, fim) : valor.slice(1);
    } else {
      valor = valor.replace(/\s+#.*$/, '');           // comentário no fim da linha (valor sem aspas)
    }
    if (process.env[m[1]] === undefined) process.env[m[1]] = valor;
  }
  return true;
}
const raiz = path.resolve(__dirname, '..', '..');
carregarEnv(process.env.DOTENV_PATH || path.join(raiz, '.env'));

// O Node-RED NÃO substitui variáveis inexistentes: enviaria o texto literal "${MQTT_USER}" ao broker.
// Por isso garantimos que as usadas em flows.json sempre existam (vazias ou com o padrão do .env.example).
const padroes = { MQTT_HOST: 'demo.tbmq.io', MQTT_PORT: '1883', MQTT_USER: '', MQTT_PASSWORD: '', TELEGRAM_BOT_TOKEN: '' };
for (const k of Object.keys(padroes)) if (process.env[k] === undefined) process.env[k] = padroes[k];

const env = process.env;
const naoVazio = (v) => v !== undefined && v !== '';

const settings = {
  flowFile: 'flows.json',
  flowFilePretty: true,

  uiHost: naoVazio(env.NODE_RED_HOST) ? env.NODE_RED_HOST : '127.0.0.1',
  uiPort: naoVazio(env.NODE_RED_PORT) ? parseInt(env.NODE_RED_PORT, 10) : 1880,

  // Criptografa flows_cred.json. Se vazio, o Node-RED gera uma chave local (em .config.runtime.json).
  // NUNCA use `false` aqui: isso gravaria credenciais em texto claro.
  credentialSecret: naoVazio(env.NODE_RED_CREDENTIAL_SECRET) ? env.NODE_RED_CREDENTIAL_SECRET : undefined,

  functionExternalModules: false,   // nós function não podem instalar/usar módulos npm arbitrários
  functionGlobalContext: {},
  exportGlobalContextKeys: false,

  logging: { console: { level: 'info', metrics: false, audit: false } },
  editorTheme: { projects: { enabled: false }, tours: false },

  // Privacidade: não envia telemetria/uso ao projeto Node-RED e não mostra o diálogo de
  // "Enable Update Notifications" na primeira abertura do editor.
  telemetry: { enabled: false, updateNotification: false },
};

// Proteção do editor (opcional)
if (naoVazio(env.NODE_RED_ADMIN_USER) && naoVazio(env.NODE_RED_ADMIN_PASSWORD_HASH)) {
  settings.adminAuth = {
    type: 'credentials',
    users: [{ username: env.NODE_RED_ADMIN_USER, password: env.NODE_RED_ADMIN_PASSWORD_HASH, permissions: '*' }],
  };
}
// Proteção do dashboard /ui (opcional)
if (naoVazio(env.DASHBOARD_USER) && naoVazio(env.DASHBOARD_PASSWORD_HASH)) {
  settings.httpNodeAuth = { user: env.DASHBOARD_USER, pass: env.DASHBOARD_PASSWORD_HASH };
}

// Aviso (não bloqueia) se expuseram o Node-RED na rede sem autenticação
if (settings.uiHost !== '127.0.0.1' && settings.uiHost !== 'localhost' && !settings.adminAuth) {
  console.warn('[casa-inteligente] ATENCAO: NODE_RED_HOST=' + settings.uiHost +
    ' expõe o EDITOR na rede sem autenticação. Defina NODE_RED_ADMIN_USER e NODE_RED_ADMIN_PASSWORD_HASH.');
}

module.exports = settings;
