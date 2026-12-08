# Arquitetura

Caminho dos dados: **ESP32 → Wi-Fi → MQTT → Node-RED → Dashboard → Notificações (Telegram)**.

```mermaid
sequenceDiagram
    participant ESP as ESP32
    participant B as Broker MQTT
    participant NR as Node-RED
    participant UI as Dashboard
    participant TG as Telegram
    ESP->>B: CONNECT (LWT: status="offline", retido)
    ESP->>B: status = "online" (retido)
    loop a cada 2 s e a cada mudança de porta/presença
        ESP->>B: <base>/<room>/<device>/telemetry (JSON)
    end
    B->>NR: telemetry / status
    NR->>NR: validar, atualizar estado, avaliar regras
    NR->>UI: estado completo do painel
    NR->>TG: alerta / lembrete / normalizado
    Note over ESP,B: queda do ESP32 => broker publica LWT "offline"
    B->>NR: status = "offline"
    NR->>UI: ESP32 desconectado
    NR->>TG: ESP32 offline
```

## Responsabilidade de cada parte

| Parte | Responsabilidade |
|---|---|
| **DHT22** | Temperatura (°C) e umidade (%). Leitura a cada 2 s; fora da faixa (T −40…80 °C, U 0…100 %) ou `NaN` é tratada como inválida |
| **PIR** | `presenca` = 1 com movimento, 0 sem |
| **LDR** | `luz` em 0–100 % (leitura ADC 12 bits mapeada; inversão configurável em `LDR_INVERTIDO`) |
| **Chave da porta** | `porta` = 1 aberta, 0 fechada (`INPUT_PULLUP`; contato aberto = HIGH) |
| **Firmware** | Lê, valida, monta JSON, publica; reconecta Wi-Fi/MQTT; publica *online* e configura o LWT |
| **Broker** | Entrega mensagens; publica o LWT quando o ESP32 cai sem avisar |
| **Node-RED** | Valida cada mensagem, mantém o estado por dispositivo, avalia regras, alimenta o dashboard e o Telegram |

## Tópicos MQTT

```
<MQTT_TOPIC_BASE>/<ROOM_ID>/<DEVICE_ID>/telemetry   QoS 0, não retido
<MQTT_TOPIC_BASE>/<ROOM_ID>/<DEVICE_ID>/status      QoS 1, retido: "online" | "offline"
```

Exemplo: `casa-inteligente-0123456789abcdef01234567/sala/esp32-sala-01/telemetry`.
O Node-RED assina `<base>/+/+/telemetry` e `<base>/+/+/status`, então **novos cômodos/dispositivos já são recebidos sem alterar o fluxo**.

> O `mqtt in` do Node-RED não expande variáveis de ambiente no campo de tópico (verificado). Por isso a assinatura é feita por mensagem (`action: "subscribe"`) a partir de `MQTT_TOPIC_BASE`, e é refeita automaticamente se o broker reconectar (verificado).

## Formato do JSON de telemetria (esquema v1)

```json
{"v":1,"temp":24.5,"umid":55.0,"luz":70,"presenca":1,"porta":0,"rssi":-58,"uptime":1234}
```

| Campo | Tipo | Significado |
|---|---|---|
| `v` | inteiro | versão do esquema (hoje 1). Mudanças incompatíveis incrementam este valor |
| `temp` | número ou `null` | °C; `null` = DHT22 sem leitura válida |
| `umid` | número ou `null` | % de umidade relativa; `null` idem |
| `luz` | inteiro 0–100 | luminosidade em % |
| `presenca` | 0 ou 1 | 1 = movimento detectado |
| `porta` | 0 ou 1 | **1 = aberta**, 0 = fechada |
| `rssi` | inteiro | intensidade do Wi-Fi (dBm) |
| `uptime` | inteiro | segundos desde o boot |

`room` e `device` **não** vão no JSON: vêm do tópico (fonte única, evita divergência).
Tamanho máximo medido no teste de pior caso: abaixo de `JSON_MAX` (160 bytes).

## Frequência de envio

- Telemetria periódica: a cada **2 s** (`PUBLISH_INTERVALO_MS`).
- Publicação imediata quando `porta` ou `presenca` muda (mínimo 300 ms entre publicações).
- DHT22 lido a cada 2 s (mínimo do sensor), sem bloquear o laço.

## Validação no Node-RED

Cada mensagem passa por **Normalizar telemetria**: tópico no formato esperado, JSON objeto, faixas dos campos. Mensagem inválida é descartada com aviso no log e entra no log de eventos do dashboard; campo inválido isolado vira `null`. Nenhuma mensagem inválida gera alerta no Telegram.

## Regras de alerta

As regras funcionam **por estado**: avisam na entrada, lembram a cada `ALERT_REPEAT_MIN` e avisam ao normalizar. Mensagens simultâneas não se mascaram (o fluxo original enviava uma só por vez e descartava as demais).

| Chave | Nível | Condição (padrão) | Variável |
|---|---|---|---|
| `temp_alta` | alerta | `temp` > 30 °C; normaliza abaixo de 29 °C (histerese 1 °C) | `ALERT_TEMP_MAX`, `ALERT_TEMP_HYSTERESIS` |
| `porta_sem_presenca` | alerta | porta aberta **e** sem presença por ≥ 10 s | `ALERT_DOOR_NO_PRESENCE_S` |
| `porta_aberta_longa` | atenção | porta aberta por ≥ 120 s | `ALERT_DOOR_OPEN_S` |
| `sensor_dht` | atenção | 3 mensagens seguidas com `temp`/`umid` nulos | `ALERT_DHT_FAIL_MSGS` |
| `offline` | alerta | sem telemetria por > 15 s **ou** LWT "offline" | `OFFLINE_TIMEOUT_S` |
| variação brusca | atenção (evento) | \|Δtemp\| > 5 °C entre leituras; no máx. 1 a cada 5 min | `ALERT_TEMP_JUMP` |

Detecção de "offline" por tempo tem latência de até `OFFLINE_TIMEOUT_S` + 2 s (verificação a cada 2 s). O lembrete periódico não se aplica ao alerta `offline`.
Telegram: no máximo `TELEGRAM_MAX_PER_MIN` (20) mensagens por minuto; as excedentes são descartadas com aviso no log.

## Estado do painel

Uma função (`Atualizar estado do painel`) mantém **um objeto por dispositivo** (`tel`, `con`, `alertas`, `eventos`) e o envia inteiro ao painel a cada mudança. Assim, ao recarregar a página, o último estado completo é reexibido.
O painel mostra **um dispositivo**: o definido em `DASHBOARD_DEVICE_ID` ou, se vazio, o primeiro que enviar dados (fixado até reiniciar o Node-RED). As regras de alerta e o Telegram valem para **todos** os dispositivos.

## Dependências

| Componente | Dependência (versão testada) |
|---|---|
| Firmware | `PubSubClient` 2.8, `DHT sensor library` 1.4.7, `Adafruit Unified Sensor` 1.1.15 (versões lidas nos repositórios; sem versão fixa em `libraries.txt`, o Wokwi escolhe a versão disponível) |
| Node-RED | `node-red` 4.1.18, `node-red-dashboard` 3.6.6, `node-red-contrib-telegrambot` 19.0.5 (fixadas em `node-red/package.json`) |
| Ferramentas | Node.js ≥ 18; Python 3 e `g++` apenas para os testes |

## Pontos de extensão

- **Novo sensor**: acrescente o campo no JSON (firmware), na validação (`Normalizar telemetria`) e, se necessário, em uma regra. Mantenha campos antigos e incremente `v` só se algo deixar de ser compatível.
- **Novo cômodo/ESP32**: use outro `ROOM_ID`/`DEVICE_ID` em `secrets.h`; nada muda no Node-RED.
- **Histórico em banco / app próprio**: assine `<base>/+/+/telemetry` com qualquer cliente MQTT.
- **Controle remoto**: reserve `<base>/<room>/<device>/command` (não implementado).
