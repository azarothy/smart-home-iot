/*
 * Casa Inteligente — firmware do nó de sensores (ESP32)
 *
 * Lê DHT22 (temperatura/umidade), PIR (presença), LDR (luminosidade) e chave
 * magnética/deslizante (porta) e publica um JSON via MQTT.
 *
 * Tópicos (ver docs/arquitetura.md):
 *   <BASE>/<ROOM>/<DEVICE>/telemetry   JSON com as leituras
 *   <BASE>/<ROOM>/<DEVICE>/status      "online" / "offline" (retido; "offline" é o LWT)
 *
 * Configuração: config.h (padrões públicos) e secrets.h (credenciais, NÃO versionado).
 */
#include <Arduino.h>
#include "config.h"          // antes dos demais: define MQTT_USE_TLS, pinos etc.
#include <WiFi.h>
#if MQTT_USE_TLS
  #include <WiFiClientSecure.h>
#endif
#include <PubSubClient.h>
#include <DHT.h>

// ---------- Estado ----------
struct Leitura {
  float temp;      // °C — válido somente se dhtOk
  float umid;      // % — válido somente se dhtOk
  bool  dhtOk;
  int   luz;       // 0..100 (%)
  int   presenca;  // 0 sem movimento, 1 movimento
  int   porta;     // 0 fechada, 1 aberta
};

static DHT dht(PIN_DHT, DHT22);
#if MQTT_USE_TLS
  static WiFiClientSecure netClient;
#else
  static WiFiClient netClient;
#endif
static PubSubClient mqtt(netClient);

static Leitura atual = { NAN, NAN, false, 0, 0, 0 };
static char topicTelemetria[TOPIC_MAX];
static char topicStatus[TOPIC_MAX];
static char clientId[48];

static bool          dhtJaLido        = false;
static int           falhasDht        = 0;
static unsigned long tUltimoDht       = 0;
static unsigned long tUltimaPub       = 0;
static bool          publicarAgora    = true;   // força publicação (boot / após reconectar)
static int           pubPresenca      = -1;     // último valor publicado
static int           pubPorta         = -1;
static bool          wifiTentando     = false;
static bool          wifiEstavaOk     = false;
static unsigned long tInicioWifi      = 0;
static unsigned long tProximoMqtt     = 0;
static unsigned long backoffMqtt      = MQTT_BACKOFF_MIN_MS;

// ---------- Utilidades ----------

// Converte a leitura bruta do LDR (0..4095) em 0..100 %.
int lerLuz() {
  int pct = map(analogRead(PIN_LUZ), 0, 4095, 0, 100);
  pct = constrain(pct, 0, 100);
  return LDR_INVERTIDO ? 100 - pct : pct;
}

// Monta o JSON de telemetria. Leituras do DHT inválidas viram null.
// Retorna o tamanho escrito (>= n indica truncamento).
int montarJson(char* out, size_t n, const Leitura& r, int rssi, unsigned long uptimeS) {
  char t[12], u[12];
  if (r.dhtOk) {
    snprintf(t, sizeof t, "%.1f", r.temp);
    snprintf(u, sizeof u, "%.1f", r.umid);
  } else {
    snprintf(t, sizeof t, "null");
    snprintf(u, sizeof u, "null");
  }
  return snprintf(out, n,
    "{\"v\":%d,\"temp\":%s,\"umid\":%s,\"luz\":%d,\"presenca\":%d,\"porta\":%d,\"rssi\":%d,\"uptime\":%lu}",
    SCHEMA_VERSAO, t, u, r.luz, r.presenca, r.porta, rssi, uptimeS);
}

// DHT22: leitura a cada DHT_INTERVALO_MS, sem bloquear o loop.
void atualizarDht(unsigned long agora) {
  if (dhtJaLido && (agora - tUltimoDht) < DHT_INTERVALO_MS) return;
  tUltimoDht = agora;
  dhtJaLido = true;
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  bool valido = !isnan(t) && !isnan(h) && t >= -40.0f && t <= 80.0f && h >= 0.0f && h <= 100.0f;
  if (valido) {
    atual.temp = t;
    atual.umid = h;
    atual.dhtOk = true;
    falhasDht = 0;
  } else {
    Serial.println("[DHT] leitura invalida");
    if (++falhasDht >= DHT_FALHAS_PARA_ERRO) atual.dhtOk = false;
  }
}

void lerEntradasRapidas() {
  atual.luz      = lerLuz();
  atual.presenca = (digitalRead(PIN_PIR)   == HIGH) ? 1 : 0;
  atual.porta    = (digitalRead(PIN_PORTA) == HIGH) ? 1 : 0;  // pull-up: aberto = HIGH
}

void publicarTelemetria(unsigned long agora) {
  char json[JSON_MAX];
  int n = montarJson(json, sizeof json, atual, WiFi.RSSI(), agora / 1000UL);
  if (n <= 0 || n >= (int)sizeof json) {
    Serial.println("[MQTT] JSON truncado; aumente JSON_MAX");
    return;
  }
  bool ok = mqtt.connected() && mqtt.publish(topicTelemetria, json);
  tUltimaPub = agora;
  if (ok) {
    pubPresenca = atual.presenca;
    pubPorta    = atual.porta;
    publicarAgora = false;
  }
  Serial.print(ok ? "[PUB] " : "[PUB-FALHOU] ");
  Serial.println(json);
}

// ---------- Conexões ----------

void garantirWifi(unsigned long agora) {
  if (WiFi.status() == WL_CONNECTED) {
    if (!wifiEstavaOk) {
      Serial.print("[WiFi] conectado, IP ");
      Serial.println(WiFi.localIP());
    }
    wifiEstavaOk = true;
    wifiTentando = false;
    return;
  }
  if (wifiEstavaOk) {
    Serial.println("[WiFi] conexao perdida");
    wifiEstavaOk = false;
    wifiTentando = false;
  }
  if (!wifiTentando || (agora - tInicioWifi) > WIFI_TIMEOUT_MS) {
    Serial.println("[WiFi] (re)conectando...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    tInicioWifi = agora;
    wifiTentando = true;
  }
}

void garantirMqtt(unsigned long agora) {
  if (mqtt.connected()) return;
  if (WiFi.status() != WL_CONNECTED) return;
  if ((long)(agora - tProximoMqtt) < 0) return;   // aguardando o backoff

  Serial.print("[MQTT] conectando em ");
  Serial.print(MQTT_HOST);
  Serial.print(":");
  Serial.println(MQTT_PORT);

  bool ok;
  if (strlen(MQTT_USER) > 0) {
    ok = mqtt.connect(clientId, MQTT_USER, MQTT_PASSWORD, topicStatus, 1, true, "offline");
  } else {
    ok = mqtt.connect(clientId, topicStatus, 1, true, "offline");
  }

  if (ok) {
    Serial.println("[MQTT] conectado");
    mqtt.publish(topicStatus, "online", true);
    backoffMqtt = MQTT_BACKOFF_MIN_MS;
    publicarAgora = true;
  } else {
    Serial.print("[MQTT] falhou, rc=");
    Serial.print(mqtt.state());
    Serial.print("; nova tentativa em ");
    Serial.print(backoffMqtt);
    Serial.println(" ms");
    tProximoMqtt = agora + backoffMqtt;
    backoffMqtt = min(backoffMqtt * 2, (unsigned long)MQTT_BACKOFF_MAX_MS);
  }
}

// ---------- Arduino ----------

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_PORTA, INPUT_PULLUP);
  dht.begin();

  int a = snprintf(topicTelemetria, sizeof topicTelemetria, "%s/%s/%s/telemetry", MQTT_TOPIC_BASE, ROOM_ID, DEVICE_ID);
  int b = snprintf(topicStatus,     sizeof topicStatus,     "%s/%s/%s/status",    MQTT_TOPIC_BASE, ROOM_ID, DEVICE_ID);
  if (a >= (int)sizeof topicTelemetria || b >= (int)sizeof topicStatus) {
    Serial.println("[ERRO] topico longo demais; encurte MQTT_TOPIC_BASE/ROOM_ID/DEVICE_ID ou aumente TOPIC_MAX");
  }
  // Sufixo aleatório: dois dispositivos com o mesmo client id se derrubariam no broker.
  snprintf(clientId, sizeof clientId, "casa-%s-%04x", DEVICE_ID, (unsigned)random(0x10000));

  Serial.println("\n== Casa Inteligente ==");
  Serial.print("dispositivo: "); Serial.println(DEVICE_ID);
  Serial.print("topico: ");      Serial.println(topicTelemetria);
  if (strcmp(MQTT_TOPIC_BASE, TOPIC_BASE_PADRAO) == 0) {
    Serial.println("[AVISO] prefixo de topico padrao: em broker publico seus dados ficam visiveis a todos. Defina MQTT_TOPIC_BASE em secrets.h.");
  }

#if MQTT_USE_TLS
  netClient.setCACert(MQTT_CA_CERT);
  configTime(0, 0, "pool.ntp.org");   // validação de certificado exige data/hora corretas
#endif

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setKeepAlive(MQTT_KEEPALIVE_S);
  mqtt.setSocketTimeout(MQTT_SOCKET_TIMEOUT_S);
  mqtt.setBufferSize(320);
}

void loop() {
  unsigned long agora = millis();

  garantirWifi(agora);
  garantirMqtt(agora);
  mqtt.loop();

  atualizarDht(agora);
  lerEntradasRapidas();

  bool mudou = (pubPresenca != atual.presenca) || (pubPorta != atual.porta);
  bool intervaloVencido = (agora - tUltimaPub) >= PUBLISH_INTERVALO_MS;
  bool podePorEvento    = (agora - tUltimaPub) >= EVENTO_INTERVALO_MIN_MS;

  if (mqtt.connected() && (publicarAgora || intervaloVencido || (mudou && podePorEvento))) {
    publicarTelemetria(agora);
  }
  delay(10);
}
