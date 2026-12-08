# Firmware (ESP32)

Nó de sensores: lê DHT22, PIR, LDR e a chave da porta e publica telemetria via MQTT.
Esta pasta é **o projeto completo do Wokwi** (`sketch.ino`, `config.h`, `diagram.json`, `libraries.txt`).

## Arquivos

| Arquivo | Versionado | Função |
|---|---|---|
| `sketch.ino` | sim | Lógica: leituras, JSON, reconexão Wi-Fi/MQTT, LWT |
| `config.h` | sim | Padrões **não secretos**: pinos, tempos, rede/broker públicos do simulador |
| `secrets.example.h` | sim | Modelo — copie para `secrets.h` |
| `secrets.h` | **não** (ignorado) | Seus valores reais |
| `diagram.json` | sim | Circuito do Wokwi |
| `libraries.txt` | sim | Bibliotecas do Wokwi |

`config.h` inclui o `secrets.h` automaticamente **se ele existir** (`__has_include`). Sem ele, valem os padrões do simulador. Qualquer macro de `config.h` pode ser sobrescrita no `secrets.h`.

## Ligações (confere com `diagram.json`)

| Sensor | Pino do sensor | ESP32-S2 |
|---|---|---|
| DHT22 | SDA | GPIO 5 (VCC 3V3, GND) |
| PIR | OUT | GPIO 6 (VCC 3V3, GND) |
| Módulo LDR | AO | GPIO 4 (VCC 3V3, GND) |
| Chave da porta | terminal 2 (central) | GPIO 7; terminal 1 no GND |

Lógica da porta: `INPUT_PULLUP`. Chave ligando ao GND → LOW → **porta fechada (0)**; contato aberto → HIGH → **porta aberta (1)**. Um sensor magnético (reed) em hardware real se comporta igual: ímã próximo fecha o contato (porta fechada).

### Hardware real: cuidados (não testado)

- **ESP32 clássico (WROOM/DevKit V1):** GPIO 6–11 são da flash. Use, por exemplo, ADC1 em GPIO 34 (LDR), GPIO 4 (DHT22), GPIO 27 (PIR), GPIO 26 (porta), definindo `PIN_*` no `secrets.h`. Evite ADC2 (GPIO 0, 2, 4, 12–15, 25–27) para o LDR com Wi-Fi ligado.
- **PIR HC-SR501:** alimentar com 5 V; a saída (3,3 V) é compatível.
- **DHT22 avulso (sem módulo):** resistor de pull-up de 10 kΩ entre VCC e dados.
- **LDR:** se maior luz der valor analógico maior no seu módulo, defina `LDR_INVERTIDO 0`.

## Comportamento

- Publica a cada 2 s e imediatamente ao mudar porta/presença (≥ 300 ms entre envios).
- DHT22 inválido (`NaN` ou fora de −40…80 °C / 0…100 %) → mantém o último valor por 1 falha; na 2ª seguida envia `temp`/`umid` = `null`.
- Wi-Fi: religa a cada 15 s se cair. MQTT: reconecta com espera crescente (1, 2, 4, 8, 16, 30 s…) e republica o estado ao voltar.
- *Last Will*: se o ESP32 cair sem avisar, o broker publica `offline` (retido) em `…/status`.
- A senha MQTT nunca é impressa no serial; o `client_id` tem sufixo aleatório.

Formato do JSON e tópicos: [`../docs/arquitetura.md`](../docs/arquitetura.md).

## Bibliotecas

`PubSubClient`, `DHT sensor library`, `Adafruit Unified Sensor` (dependência do DHT). Versões de referência em [`../docs/arquitetura.md`](../docs/arquitetura.md#dependências).

## Arduino IDE

O `.ino` deve estar numa pasta de mesmo nome: copie os arquivos para `sketch/`. Instale a placa "esp32" pelo Gerenciador de Placas.

## Testado?

A lógica foi compilada e exercitada **no PC** contra *stubs* (`../tests/firmware`). **Não** foi compilado com o core ESP32 real nem executado no Wokwi/hardware.
