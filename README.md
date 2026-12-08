# Casa Inteligente

Monitoramento de um cômodo com **ESP32**, **MQTT** e **Node-RED**: temperatura, umidade, luminosidade, presença e estado da porta aparecem em um dashboard web, e situações de alerta são enviadas ao **Telegram**.

O projeto roda inteiramente no simulador [Wokwi](https://wokwi.com) (sem hardware) e foi estruturado para crescer: vários cômodos, vários ESP32 e novos sensores.

> **Status:** projeto acadêmico/didático. Veja em [Limitações e o que foi testado](#limitações-e-o-que-foi-testado) exatamente o que foi e o que **não** foi verificado.

---

## 1. Objetivo

Construir, de ponta a ponta, uma cadeia IoT completa e reproduzível:

`sensores → ESP32 → Wi-Fi → broker MQTT → Node-RED → dashboard + notificações`

## 2. Funcionalidades (todas implementadas)

| Área | O que existe |
|---|---|
| Sensores | Temperatura e umidade (DHT22), presença (PIR), luminosidade (LDR), porta aberta/fechada |
| Dashboard | Painel com indicadores por sensor (normal/atenção/alerta), planta do cômodo, 3 medidores, 2 gráficos (última hora), log de eventos, indicador de conexão do ESP32 e "visto há N s" |
| Alertas | Temperatura alta (com histerese), porta aberta sem ninguém na sala, porta aberta por muito tempo, sensor DHT22 sem leitura, variação brusca de temperatura, ESP32 offline |
| Notificações | Telegram, com aviso de alerta, lembrete enquanto persistir e aviso de normalização |
| Robustez | Reconexão automática de Wi-Fi e MQTT (backoff exponencial), *Last Will* (LWT) para detectar queda, leituras inválidas viram `null` em vez de parar o envio, validação de cada mensagem no Node-RED |
| Segurança | Nenhuma credencial no código; `.env` e `secrets.h` fora do Git; Node-RED escuta só em `localhost`; autenticação opcional do editor/dashboard |
| Expansão | Tópicos `<base>/<comodo>/<dispositivo>/…`; identificadores configuráveis; esquema JSON versionado |

## 3. Tecnologias

ESP32 (Arduino/C++) · bibliotecas `PubSubClient` e `DHT sensor library` · MQTT · Node-RED 4 · `node-red-dashboard` (v1) · `node-red-contrib-telegrambot` · Wokwi.

## 4. Componentes eletrônicos (simulação)

| Componente | Peça Wokwi | Função |
|---|---|---|
| Microcontrolador | `board-esp32-s2-devkitm-1` | Lê sensores e publica no MQTT |
| DHT22 | `wokwi-dht22` | Temperatura e umidade |
| PIR | `wokwi-pir-motion-sensor` | Presença |
| Módulo LDR | `wokwi-photoresistor-sensor` | Luminosidade (saída analógica AO) |
| Chave deslizante | `wokwi-slide-switch` | Simula o sensor magnético da porta |

| Sinal | GPIO | Observação |
|---|---|---|
| LDR (AO) | 4 | entrada analógica (ADC) |
| DHT22 (SDA) | 5 | |
| PIR (OUT) | 6 | |
| Porta | 7 | `INPUT_PULLUP`; outro terminal no GND; **contato aberto = HIGH = porta aberta** |

> ⚠️ Estes pinos são para o **ESP32-S2 DevKitM-1** do simulador. No ESP32 "clássico" os GPIO 6–11 ligam à memória flash e **não podem** ser usados. Ajuste `firmware/config.h` se usar outra placa. Detalhes em [`firmware/README.md`](firmware/README.md).

## 5. Arquitetura

```mermaid
flowchart LR
    subgraph ESP["ESP32 (firmware/)"]
        S1[DHT22] --> F
        S2[PIR] --> F
        S3[LDR] --> F
        S4[Porta] --> F
        F[sketch.ino]
    end
    F -- "Wi-Fi + MQTT<br/>telemetry / status" --> B[(Broker MQTT)]
    B --> NR
    subgraph NR["Node-RED (node-red/)"]
        V[Validar] --> R[Regras de alerta]
        V --> E[Estado do painel]
        R --> E
        R --> T[Telegram]
    end
    E --> D[Dashboard /ui]
    T --> TG[(Telegram)]
```

Tópicos e formato do JSON: [`docs/arquitetura.md`](docs/arquitetura.md).

## 6. Estrutura de pastas

```
CASA-INTELIGENTE/
├── firmware/              # projeto do ESP32 = arquivos que o Wokwi precisa, juntos
│   ├── sketch.ino
│   ├── config.h           # padrões NÃO secretos (pinos, tempos, padrões do simulador)
│   ├── secrets.example.h  # modelo -> copie para secrets.h (ignorado pelo Git)
│   ├── diagram.json       # circuito do Wokwi
│   ├── libraries.txt
│   └── README.md
├── node-red/
│   ├── flows.json         # fluxo (importar no editor)
│   ├── package.json       # dependências fixadas (versões testadas)
│   ├── settings/settings.js
│   └── README.md
├── docs/                  # arquitetura, instalação, configuração, segurança, auditoria
├── scripts/               # setup.js, start.js, validate_project.py
├── tests/                 # testes do firmware (host) e de integração (Node-RED)
├── .env.example           # modelo de configuração (valores fictícios)
├── .gitignore
├── LICENSE
└── package.json
```

> A pasta `simulation/` sugerida originalmente foi **unida** a `firmware/`: o Wokwi exige `sketch.ino`, `diagram.json` e `libraries.txt` no mesmo projeto, e separá-los criaria cópias duplicadas.

## 7. Instalação rápida

Requisitos: **Node.js 18+** (inclui `npm`) e, para a simulação, uma conta/navegador no Wokwi.

```bash
# 1) Dependências do Node-RED e criação do .env
npm run setup

# 2) Edite o .env (veja "Configuração" abaixo)

# 3) Inicie o Node-RED
npm start
```

Abra o editor em <http://127.0.0.1:1880/> e o dashboard em <http://127.0.0.1:1880/ui>.
Guia completo (inclusive Windows): [`docs/instalacao.md`](docs/instalacao.md).

## 8. Configuração

1. **Gere um prefixo de tópicos único** (importante em broker público):
   ```bash
   openssl rand -hex 12     # ou use qualquer texto longo e aleatório
   ```
2. No `.env`: `MQTT_TOPIC_BASE=casa-inteligente-<valor gerado>`.
3. No firmware: copie `firmware/secrets.example.h` para `firmware/secrets.h`, descomente `MQTT_TOPIC_BASE` e use **o mesmo valor**.
4. Demais variáveis (alertas, Telegram, autenticação): [`docs/configuracao.md`](docs/configuracao.md).

## 9. Executar a simulação no Wokwi

1. Em <https://wokwi.com> crie um projeto **ESP32-S2** (ou "New Project → Arduino/ESP32").
2. Substitua/crie os arquivos com o conteúdo de `firmware/`: `sketch.ino`, `config.h`, `diagram.json`, `libraries.txt`.
3. Crie também `secrets.h` (conteúdo baseado em `secrets.example.h`) **apenas com** `MQTT_TOPIC_BASE` (e `DEVICE_ID`/`ROOM_ID`, se quiser). Wi-Fi (`Wokwi-GUEST`) e broker de demonstração já são os padrões.
4. Clique em **Start**. No monitor serial devem aparecer `[WiFi] conectado`, `[MQTT] conectado` e linhas `[PUB] {...}`.
5. Mexa nos sensores (temperatura do DHT22, chave da porta, PIR, luz do LDR) e veja o dashboard reagir.

## 10. Configurar o MQTT

O padrão é o broker público de demonstração `demo.tbmq.io` (porta 1883, usuário `demo`, sem senha). **É público**: qualquer pessoa que souber o tópico lê os seus dados. Por isso o prefixo aleatório é obrigatório na prática. Para uso real, use um broker próprio com autenticação e TLS — veja [`docs/seguranca.md`](docs/seguranca.md).

## 11. Importar o fluxo no Node-RED (uma única vez)

1. Com `npm start` rodando, abra <http://127.0.0.1:1880/>.
2. Menu (☰) → **Import** → **select a file to import** → `node-red/flows.json` → **Import**.
3. Clique em **Deploy**. O log deve mostrar `Connected to broker`.
4. (Opcional) Apague a aba vazia "Flow 1".

O arquivo guarda apenas referências `${MQTT_USER}`, `${MQTT_PASSWORD}`, `${TELEGRAM_BOT_TOKEN}` — os valores reais vêm do `.env`.

## 12. Notificações do Telegram (opcional)

1. No Telegram, converse com **@BotFather** → `/newbot` → copie o **token**.
2. Envie qualquer mensagem ao seu bot e descubra o **chat id** (passo a passo em [`docs/configuracao.md`](docs/configuracao.md#telegram)).
3. No `.env`: `TELEGRAM_BOT_TOKEN=...` e `TELEGRAM_CHAT_ID=...`. Reinicie (`Ctrl+C`, `npm start`).

Sem esses valores o sistema funciona normalmente; os alertas aparecem só no dashboard.

## 13. Como usar e testar

- Dashboard: <http://127.0.0.1:1880/ui>.
- No Wokwi, aumente a temperatura do DHT22 acima de 30 °C → alerta "Temperatura alta".
- Deslize a chave da porta para "aberta" e deixe o PIR sem movimento por 10 s → "Porta aberta e ninguém na sala".
- Pare a simulação → após ~15 s o painel mostra "ESP32 desconectado" e o alerta de offline.

## 14. Solução de problemas

| Sintoma | Causa provável | O que fazer |
|---|---|---|
| Dashboard em "Aguardando dados" | Prefixo diferente entre firmware e `.env`, ou broker inacessível | Confira `MQTT_TOPIC_BASE` nos dois lados; veja o monitor serial |
| Log: `Connection failed to broker` | Host/porta/usuário errados | Revise `MQTT_HOST/PORT/USER/PASSWORD` no `.env` e reinicie |
| Broker recebe usuário literal `${MQTT_USER}` | Variável ausente do ambiente | Mantenha todas as linhas do `.env.example` no `.env` (o `settings.js` já define padrões vazios) |
| `[telegram sender] bot not initialized` | Token vazio | Defina `TELEGRAM_BOT_TOKEN` |
| Telegram não recebe nada | `TELEGRAM_CHAT_ID` ausente (há 1 aviso no log) | Defina o chat id |
| `temp` e `umid` aparecem como `—` | DHT22 sem leitura válida | Verifique a ligação (GPIO 5); o alerta "Sensor DHT22" dispara após 3 mensagens |
| Wokwi: erro de biblioteca | `libraries.txt` não carregado | Confira as 3 linhas do arquivo |
| Editor inacessível de outro computador | Escuta só em `127.0.0.1` por segurança | Veja `NODE_RED_HOST` e **habilite autenticação** antes de expor |

Mais casos em [`docs/instalacao.md`](docs/instalacao.md).

## 15. Cuidados de segurança (resumo)

- **Nunca** envie ao GitHub: `.env`, `firmware/secrets.h`, `node-red/runtime/`, tokens, senhas.
- Se algum segredo já foi publicado, **troque/revogue** (ex.: `/revoke` no @BotFather); apagar do código **não** remove do histórico do Git.
- Broker público = dados públicos; use prefixo aleatório ou broker próprio.
- Antes de publicar: `npm run validate`. Guia completo e checklist: [`docs/seguranca.md`](docs/seguranca.md).

## 16. Testes

```bash
npm run validate           # consistência estática + varredura de segredos
npm run test:firmware      # sketch real compilado no PC com stubs (g++ e python3)
npm run test:integration   # Node-RED real + broker + Telegram SIMULADO (~1 min, instala dependências de teste)
```

Detalhes e limites: [`tests/README.md`](tests/README.md).

## Limitações e o que foi testado

**Verificado automaticamente:** lógica do firmware (host, com stubs), consistência de pinos/tópicos/campos, fluxo completo no Node-RED real com broker autenticado, regras de alerta (13 mensagens esperadas na ordem), importação pelo editor, autenticação do editor/dashboard, `.gitignore` com o Git, dashboard renderizado em Chromium (desktop e celular).

**NÃO verificado (dependia de hardware, internet ou serviços externos):**
- compilação com o *core* ESP32 real e execução no **Wokwi** (feita só em PC com stubs);
- conexão real a `demo.tbmq.io` e à API real do **Telegram** (usado servidor simulado);
- ligação em **hardware físico** e o caminho **TLS** do firmware (apenas compila);
- scripts em Windows/macOS (testados só em Linux).

## 17. Possíveis melhorias futuras

- Migrar para o **Dashboard 2.0** (`@flowfuse/node-red-dashboard`): o pacote v1 usado aqui está sem manutenção oficial.
- Persistir histórico em banco (InfluxDB/SQLite) — hoje os gráficos ficam em memória.
- Vários dispositivos no mesmo painel (hoje o painel mostra um por vez; veja `DASHBOARD_DEVICE_ID`).
- Controle remoto de atuadores (tópico `…/command`), autenticação por dispositivo (ACL no broker) e TLS.
- Aplicação web própria consumindo o mesmo esquema JSON.

## Licença

[MIT](LICENSE). Confirme com todos os autores (e com a instituição, se aplicável) antes de publicar.
