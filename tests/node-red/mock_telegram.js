// Servidor HTTP que imita a API do Telegram o suficiente para o nó "telegram sender".
// Grava cada sendMessage em <arquivo> (uma linha JSON por mensagem). Uso: node mock_telegram.js <porta> <arquivo>
const http = require('http'), fs = require('fs');
const [port, out] = [+process.argv[2] || 18090, process.argv[3] || 'telegram_msgs.jsonl'];
fs.writeFileSync(out, '');
http.createServer((req, res) => {
  let body = ''; req.on('data', c => body += c);
  req.on('end', () => {
    const m = req.url.match(/^\/bot([^/]+)\/(\w+)/) || [];
    const [, token, metodo] = m;
    let params = {};
    try { params = JSON.parse(body); } catch (e) { params = Object.fromEntries(new URLSearchParams(body)); }
    let result = true;
    if (metodo === 'getMe') result = { id: 1, is_bot: true, first_name: 'Mock', username: 'mockbot' };
    else if (metodo === 'getUpdates') result = [];
    else if (metodo === 'sendMessage') {
      fs.appendFileSync(out, JSON.stringify({ token, chat_id: params.chat_id, text: params.text, t: Date.now() }) + '\n');
      result = { message_id: 1, date: Math.floor(Date.now() / 1000), chat: { id: +params.chat_id, type: 'private' }, text: params.text };
    }
    res.setHeader('Content-Type', 'application/json');
    res.end(JSON.stringify({ ok: true, result }));
  });
}).listen(port, '127.0.0.1', () => console.log('mock telegram em', port));
