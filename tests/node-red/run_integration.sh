#!/usr/bin/env bash
# Teste de integração ponta a ponta (tudo local, sem internet):
#   broker MQTT com autenticação (aedes) + Node-RED real + Telegram SIMULADO + cenário de sensores.
# Requer: node >= 18, npm, python3. Instala as dependências de teste em tests/node-red/node_modules.
set -u
cd "$(dirname "$0")"
AQUI=$(pwd); RAIZ=$(cd ../.. && pwd)
[ -d node_modules/node-red ] || npm install --no-audit --no-fund >/dev/null 2>&1 || { echo "npm install falhou"; exit 2; }
export NM="$AQUI/node_modules"
TMP=$(mktemp -d); PB=18950; PT=18951; PNR=11950
# credenciais FICTÍCIAS só para este teste
export MQTT_HOST=127.0.0.1 MQTT_PORT=$PB MQTT_USER=usuario-teste MQTT_PASSWORD=senha-teste-fake MQTT_TOPIC_BASE=casa-teste
export TELEGRAM_BOT_TOKEN=TOKEN-FICTICIO-123 TELEGRAM_CHAT_ID=424242
export ALERT_DOOR_NO_PRESENCE_S=3 ALERT_DOOR_OPEN_S=6 OFFLINE_TIMEOUT_S=6
PIDS=()
limpar(){ for p in "${PIDS[@]}"; do kill "$p" 2>/dev/null; done; }
trap limpar EXIT
cat > "$TMP/broker.js" <<'JS'
const aedes=require(process.env.NM+'/aedes')(),net=require('net');
aedes.authenticate=(c,u,p,cb)=>cb(null,u===process.env.MQTT_USER&&!!p&&p.toString()===process.env.MQTT_PASSWORD);
net.createServer(aedes.handle).listen(+process.argv[2],'127.0.0.1');
JS
node "$TMP/broker.js" $PB & PIDS+=($!)
node mock_telegram.js $PT "$TMP/tg.jsonl" >/dev/null & PIDS+=($!)
# userDir de teste: o fluxo entregue, apenas apontando o bot para o mock
mkdir -p "$TMP/ud"; ln -s "$NM" "$TMP/ud/node_modules"
echo "module.exports={uiPort:$PNR,uiHost:'127.0.0.1',credentialSecret:false,logging:{console:{level:'info'}}};" > "$TMP/ud/settings.js"
echo '[{"id":"t0","type":"tab","label":"vazio"}]' > "$TMP/ud/flows.json"
python3 - "$RAIZ/node-red/flows.json" "$TMP/flows_test.json" $PT <<'PY'
import json,sys
d=json.load(open(sys.argv[1],encoding='utf-8'))
for n in d:
    if n['type']=='telegram bot': n['baseapiurl']=f'http://127.0.0.1:{sys.argv[3]}'
json.dump(d,open(sys.argv[2],'w',encoding='utf-8'),ensure_ascii=False)
PY
node "$NM/node-red/red.js" -u "$TMP/ud" -s "$TMP/ud/settings.js" > "$TMP/nr.log" 2>&1 & PIDS+=($!)
for i in $(seq 1 30); do curl -s localhost:$PNR/flows >/dev/null 2>&1 && break; sleep 1; done
# Importa como o botão Import+Deploy do editor (credenciais ${VAR} vão no corpo; o arquivo nunca guarda segredos)
code=$(curl -s -o /dev/null -w "%{http_code}" -X POST localhost:$PNR/flows -H 'Content-Type: application/json' \
       -H 'Node-RED-Deployment-Type: full' --data @"$TMP/flows_test.json")
echo "deploy: HTTP $code"; [ "$code" = 204 ] || { cat "$TMP/nr.log" | tail -20; exit 1; }
sleep 8
grep -q "Connected to broker" "$TMP/nr.log" && echo "ok: Node-RED autenticou no broker com credenciais do ambiente" || { echo "FALHA: sem conexão MQTT"; tail -20 "$TMP/nr.log"; exit 1; }
echo "executando cenário (~1 min)..."
node scenario_alerts.js $PB $MQTT_USER $MQTT_PASSWORD $MQTT_TOPIC_BASE > "$TMP/fases.log" 2>&1
sleep 3
python3 check_alerts.py "$TMP/tg.jsonl" "$TELEGRAM_BOT_TOKEN" "$TELEGRAM_CHAT_ID"; rc=$?
echo; echo "--- avisos do Node-RED durante o teste (esperados: 3 descartes de mensagens inválidas):"
grep -E "\[warn\]|\[error\]" "$TMP/nr.log" | grep -vE "Using unencrypted|Projects disabled" | sed 's/^/   /'
echo "--- segredos vazaram no log do Node-RED?"
grep -cE "senha-teste-fake|TOKEN-FICTICIO" "$TMP/nr.log" | sed 's/^/   ocorrências: /'
exit $rc
