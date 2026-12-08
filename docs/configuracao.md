# Configuração

Toda a configuração fica em **dois lugares locais, nunca versionados**:

| Onde | Para quê | Modelo versionado |
|---|---|---|
| `.env` (raiz) | Node-RED: broker, tópicos, Telegram, limites de alerta, autenticação | `.env.example` |
| `firmware/secrets.h` | ESP32: Wi-Fi, broker, tópicos, identificação | `firmware/secrets.example.h` |

O `.env` é lido pelo `node-red/settings/settings.js`. Variáveis já definidas no ambiente do sistema têm prioridade sobre o arquivo. Valores com espaço, `#` ou `$` devem ficar entre aspas simples (`'valor'`); comentários podem seguir o valor na mesma linha.

## Variáveis do Node-RED (`.env`)

### MQTT

| Variável | Padrão | Descrição |
|---|---|---|
| `MQTT_HOST` | `demo.tbmq.io` | Servidor do broker |
| `MQTT_PORT` | `1883` | Porta TCP (sem TLS) |
| `MQTT_USER` | `demo` | Usuário (o broker de demonstração usa `demo` e senha vazia) |
| `MQTT_PASSWORD` | vazio | Senha |
| `MQTT_TOPIC_BASE` | *(sem padrão útil)* | Prefixo dos tópicos; **igual ao do firmware**. Se vazio, usa `casa-inteligente-TROQUE-ESTE-PREFIXO` e registra um aviso |

TLS no Node-RED: abra o nó de configuração "Broker MQTT", marque **Use TLS** e crie/seleciona um *TLS configuration* (porta típica 8883). Não está no `flows.json` porque o broker de demonstração é usado sem TLS.

### Telegram {#telegram}

| Variável | Descrição |
|---|---|
| `TELEGRAM_BOT_TOKEN` | Token do bot, obtido no @BotFather |
| `TELEGRAM_CHAT_ID` | Número do chat (grupos têm número negativo) ou `@canal` |
| `TELEGRAM_MAX_PER_MIN` | Teto de mensagens por minuto (padrão 20) |

**Criar o bot:** no Telegram, abra **@BotFather**, envie `/newbot`, escolha nome e usuário, copie o token e coloque no `.env`.

**Descobrir o chat id** (duas opções):

1. *Pelo navegador:* envie uma mensagem qualquer ao seu bot e abra `https://api.telegram.org/bot<SEU_TOKEN>/getUpdates`; procure `"chat":{"id":NUMERO`. Atenção: o token vai na URL — não compartilhe a tela nem cole esse endereço em lugar público.
2. *Pelo Node-RED:* no fluxo há dois nós desligados ("Auxiliar: descobrir o chat id"). Ligue o `telegram receiver` e o `debug chatId`, abra o nó de configuração do bot e troque **Update Mode** para *Polling*, faça Deploy e escreva ao bot; o `chatId` aparece na barra de debug. Depois **desligue os nós e volte o modo para *None*** (sem polling, só envio).

> Estas etapas dependem da API real do Telegram e **não foram executadas** na validação (usou-se um servidor simulado do `sendMessage`). Se algo divergir, o log do Node-RED mostra o erro do nó `telegram sender`.

Sem token ou sem chat id nada quebra: os alertas continuam no dashboard (um único aviso no log).

### Regras de alerta

| Variável | Padrão | Significado |
|---|---|---|
| `ALERT_TEMP_MAX` | 30 | Limite de temperatura (°C) |
| `ALERT_TEMP_HYSTERESIS` | 1 | °C abaixo do limite para considerar normalizado |
| `ALERT_TEMP_JUMP` | 5 | Variação brusca entre leituras (°C) |
| `ALERT_DOOR_NO_PRESENCE_S` | 10 | Segundos de porta aberta sem presença |
| `ALERT_DOOR_OPEN_S` | 120 | Segundos de porta aberta para "atenção" |
| `ALERT_DHT_FAIL_MSGS` | 3 | Mensagens seguidas sem leitura do DHT22 |
| `ALERT_REPEAT_MIN` | 10 | Intervalo do lembrete enquanto o alerta persistir |
| `OFFLINE_TIMEOUT_S` | 15 | Segundos sem telemetria para considerar o ESP32 offline |

Os limites são lidos a cada mensagem; para mudar, edite o `.env` e reinicie. O medidor de temperatura tem faixas coloridas fixas (verde até 25, amarelo até 30, vermelho acima); se alterar `ALERT_TEMP_MAX`, ajuste também o nó `Temperatura` do dashboard.

### Dashboard e Node-RED

| Variável | Padrão | Descrição |
|---|---|---|
| `DASHBOARD_DEVICE_ID` | vazio | Dispositivo mostrado no painel (vazio = o primeiro que enviar dados) |
| `NODE_RED_HOST` | `127.0.0.1` | Endereço de escuta. **Só mude com autenticação ativa** |
| `NODE_RED_PORT` | `1880` | Porta |
| `NODE_RED_CREDENTIAL_SECRET` | vazio | Chave que criptografa `flows_cred.json`. Vazio = o Node-RED gera uma chave local |
| `NODE_RED_ADMIN_USER` / `NODE_RED_ADMIN_PASSWORD_HASH` | vazio | Protegem o **editor** |
| `DASHBOARD_USER` / `DASHBOARD_PASSWORD_HASH` | vazio | Protegem o **dashboard** `/ui` |

Gerar o hash bcrypt de uma senha (a senha em texto **nunca** vai no `.env`):

```bash
cd node-red/runtime && npx --no-install node-red-admin hash-pw
```

O comando pede a senha no terminal e imprime o hash (testado).

Cole o resultado entre aspas simples: `NODE_RED_ADMIN_PASSWORD_HASH='$2b$08$...'`.

## Macros do firmware (`secrets.h`)

Todas opcionais; o que não for definido usa o padrão de `firmware/config.h`.

| Macro | Padrão | Descrição |
|---|---|---|
| `WIFI_SSID` / `WIFI_PASSWORD` | `Wokwi-GUEST` / vazio | Rede Wi-Fi (padrão = rede aberta pública do simulador) |
| `MQTT_HOST` / `MQTT_PORT` | `demo.tbmq.io` / `1883` | Broker |
| `MQTT_USER` / `MQTT_PASSWORD` | `demo` / vazio | Se `MQTT_USER` for `""`, conecta sem usuário |
| `MQTT_TOPIC_BASE` | prefixo padrão (com aviso no serial) | **Defina um valor próprio** |
| `DEVICE_ID` | `esp32-sala-01` | Identificador único por placa |
| `ROOM_ID` | `sala` | Cômodo |
| `MQTT_USE_TLS` / `MQTT_CA_CERT` | `0` | TLS experimental (exige `MQTT_CA_CERT`; só compila, não testado) |
| `PIN_LUZ/PIN_DHT/PIN_PIR/PIN_PORTA` | 4 / 5 / 6 / 7 | Pinos (confira a placa!) |
| `LDR_INVERTIDO` | `1` | Inverte a leitura do LDR (mantém o comportamento original) |

Não use nomes de pessoas em `DEVICE_ID`/`ROOM_ID`: eles aparecem nos tópicos e, em broker público, ficam visíveis.

## Vários cômodos / vários ESP32

Para cada placa, defina `ROOM_ID` e `DEVICE_ID` diferentes no `secrets.h`, mantendo o **mesmo** `MQTT_TOPIC_BASE`. O Node-RED já recebe todas e aplica as regras por dispositivo; use `DASHBOARD_DEVICE_ID` para escolher qual o painel exibe.
