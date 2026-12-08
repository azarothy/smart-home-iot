#pragma once
/*
 * Configuração do firmware — Casa Inteligente
 * -------------------------------------------------------------------
 * Este arquivo contém apenas valores NÃO secretos (padrões do simulador).
 * Credenciais reais ficam em "secrets.h" (NÃO versionado, ver .gitignore).
 * Para criar o seu: copie "secrets.example.h" para "secrets.h" e edite.
 *
 * Qualquer macro abaixo pode ser sobrescrita no secrets.h.
 */

#if __has_include("secrets.h")
  #include "secrets.h"
#endif

// ---------- Identificação (não use nomes de pessoas) ----------
#ifndef DEVICE_ID
  #define DEVICE_ID "esp32-sala-01"      // único por placa: esp32-quarto-01, ...
#endif
#ifndef ROOM_ID
  #define ROOM_ID "sala"                 // cômodo monitorado por esta placa
#endif

// ---------- Wi-Fi (padrão = rede aberta do simulador Wokwi, é pública) ----------
#ifndef WIFI_SSID
  #define WIFI_SSID "Wokwi-GUEST"
#endif
#ifndef WIFI_PASSWORD
  #define WIFI_PASSWORD ""
#endif

// ---------- MQTT (padrão = broker público de demonstração, é público) ----------
#ifndef MQTT_HOST
  #define MQTT_HOST "demo.tbmq.io"
#endif
#ifndef MQTT_PORT
  #define MQTT_PORT 1883
#endif
#ifndef MQTT_USER
  #define MQTT_USER "demo"
#endif
#ifndef MQTT_PASSWORD
  #define MQTT_PASSWORD ""
#endif

// Prefixo dos tópicos. Em broker PÚBLICO qualquer pessoa pode ler/escrever
// em qualquer tópico: troque por um valor longo e aleatório (ver docs/seguranca.md).
#define TOPIC_BASE_PADRAO "casa-inteligente-TROQUE-ESTE-PREFIXO"
#ifndef MQTT_TOPIC_BASE
  #define MQTT_TOPIC_BASE TOPIC_BASE_PADRAO
#endif

// TLS (opcional, EXPERIMENTAL / não testado em hardware). Requer MQTT_CA_CERT
// (certificado da CA do broker, em PEM) definido no secrets.h e MQTT_PORT=8883.
#ifndef MQTT_USE_TLS
  #define MQTT_USE_TLS 0
#endif
#if MQTT_USE_TLS && !defined(MQTT_CA_CERT)
  #error "MQTT_USE_TLS=1 exige MQTT_CA_CERT definido em secrets.h"
#endif

// ---------- Pinos ----------
// Mapa para a placa do simulador: ESP32-S2 DevKitM-1 (confere com diagram.json).
// ATENÇÃO: no ESP32 "clássico" (WROOM/DevKit V1) os GPIO 6 a 11 ligam à flash e
// NÃO podem ser usados — ajuste os pinos abaixo se usar essa placa.
#ifndef PIN_LUZ
  #define PIN_LUZ   4   // LDR, saída analógica (AO)
#endif
#ifndef PIN_DHT
  #define PIN_DHT   5   // DHT22, dados (SDA)
#endif
#ifndef PIN_PIR
  #define PIN_PIR   6   // PIR, saída digital (OUT)
#endif
#ifndef PIN_PORTA
  #define PIN_PORTA 7   // chave da porta; outro terminal no GND, usa INPUT_PULLUP
#endif

// Porta: com INPUT_PULLUP, contato aberto = HIGH = porta ABERTA (porta=1).
// LDR: o código original calculava luz = 100 - leitura%. Mantido (1) por compatibilidade.
// Se no seu módulo MAIS luz der valor analógico MAIOR, use 0.
#ifndef LDR_INVERTIDO
  #define LDR_INVERTIDO 1
#endif

// ---------- Temporização (ms) ----------
#define PUBLISH_INTERVALO_MS    2000   // telemetria periódica
#define EVENTO_INTERVALO_MIN_MS  300   // mínimo entre publicações por mudança
#define DHT_INTERVALO_MS        2000   // o DHT22 não deve ser lido mais rápido
#define DHT_FALHAS_PARA_ERRO       2   // leituras inválidas seguidas até reportar null
#define WIFI_TIMEOUT_MS        15000   // reinicia a tentativa de Wi-Fi após este tempo
#define MQTT_BACKOFF_MIN_MS     1000
#define MQTT_BACKOFF_MAX_MS    30000
#define MQTT_KEEPALIVE_S          30
#define MQTT_SOCKET_TIMEOUT_S      5

// ---------- Limites internos ----------
#define SCHEMA_VERSAO  1
#define TOPIC_MAX     96
#define JSON_MAX     160
