#pragma once
/*
 * MODELO de credenciais locais.
 *   1) Copie este arquivo para "secrets.h" (mesma pasta).
 *   2) Descomente e preencha com os SEUS valores.
 *   3) NUNCA envie o secrets.h ao GitHub (já está no .gitignore).
 *
 * Todos os valores abaixo são FICTÍCIOS.
 * Para a simulação padrão no Wokwi este arquivo NÃO é necessário: o firmware
 * usa os padrões públicos definidos em config.h.
 */

// #define WIFI_SSID        "NomeDaSuaRede"
// #define WIFI_PASSWORD    "senha-da-sua-rede"

// #define MQTT_HOST        "broker.exemplo.local"
// #define MQTT_PORT        1883
// #define MQTT_USER        "usuario-mqtt"
// #define MQTT_PASSWORD    "senha-mqtt"

// Prefixo dos tópicos. Em broker público use algo longo e aleatório
// (ex.: gere com `openssl rand -hex 12`) e use o MESMO valor no Node-RED (.env).
// #define MQTT_TOPIC_BASE  "casa-inteligente-0123456789abcdef01234567"

// #define DEVICE_ID        "esp32-sala-01"
// #define ROOM_ID          "sala"

// TLS opcional (porta 8883) — EXPERIMENTAL, não testado em hardware
// #define MQTT_USE_TLS     1
// #define MQTT_CA_CERT     "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n"
