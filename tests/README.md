# Testes

| Comando | O que faz | Requisitos |
|---|---|---|
| `npm run validate` | 30 verificações estáticas: JSON, pinos × `diagram.json`, tópicos e campos firmware × Node-RED, IDs/fios do `flows.json`, sintaxe JS, variáveis do `.env.example`, varredura de segredos e dados pessoais | Python 3 (Node opcional) |
| `npm run test:firmware` | Compila o `sketch.ino` **real** no PC com *stubs* e roda 10 cenários | `g++` (C++17), Python 3 |
| `npm run test:integration` | Node-RED real + broker MQTT com autenticação + Telegram **simulado** + cenário de sensores; confere a sequência exata de 13 alertas | Node 18+, Python 3, internet na 1ª vez (instala dependências de teste) |

## Firmware (`tests/firmware`)

`stubs/` imita Arduino, Wi-Fi, `PubSubClient` e `DHT` com as **mesmas assinaturas** usadas (conferidas nos headers oficiais) e um relógio simulado. Cenários: operação normal e LWT, LDR, mudança imediata de porta/presença, DHT inválido (isolado, repetido, fora de faixa, desde o boot), *backoff* MQTT, queda e volta do Wi-Fi, pior caso do JSON (inclusive perto do *overflow* de `millis()`), conexão sem usuário. Também: compilação sem avisos em 3 variantes (inclusive TLS) e recusa de TLS sem certificado. Todos os JSON publicados são validados contra o esquema v1.

**Limite:** prova a lógica, não o hardware, o *core* ESP32 nem o Wokwi.

## Integração (`tests/node-red`)

Sobe tudo local e importa `flows.json` como o botão Import+Deploy do editor, com credenciais **fictícias** só para o teste. O Telegram é um servidor HTTP local (`mock_telegram.js`) que registra cada `sendMessage`. O cenário percorre: telemetria normal, temperatura alta com histerese, porta sem presença, porta aberta há muito tempo, DHT nulo, variação brusca, mensagens inválidas, queda por tempo, queda por LWT e recuperação; inclui a regressão da corrida de inicialização (status `online` antes da telemetria). Confere também que nenhum segredo aparece no log.

**Limite:** não usa o broker nem a API reais.

## Verificações manuais feitas (não automatizadas)

Importação pelo editor em Chromium; autenticação do editor e do dashboard; escuta apenas em loopback; `.gitignore` com `git check-ignore`/`git add`; capturas do dashboard (desktop e 390 px).
