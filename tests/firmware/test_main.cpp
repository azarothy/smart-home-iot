// Testes do sketch.ino no PC, com stubs e relógio simulado.
// Compila o sketch REAL (include direto). Não substitui teste em hardware/Wokwi.
// Uso: ./run.sh  (compila e executa todos os cenários)
#include "stubs/Arduino.h"
#include "stubs/WiFi.h"
#include "stubs/PubSubClient.h"
#include "stubs/DHT.h"

unsigned long g_now_ms = 0;
int g_pin[64] = {0};
int g_analog = 0;
float g_dht_t = 24.0f, g_dht_h = 55.0f;
int g_dht_reads = 0;
SerialStub Serial;
WiFiStub WiFi;

#include "../../firmware/sketch.ino"

static int falhas = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FAIL: %s (linha %d)\n", msg, __LINE__); falhas++; } \
                              else { printf("ok: %s\n", msg); } } while (0)

static void rodar_ms(unsigned long ms) {
  unsigned long fim = g_now_ms + ms;
  while (g_now_ms < fim) loop();
}
static std::vector<Pub> telemetrias() {
  std::vector<Pub> r;
  for (auto& p : mqtt.pubs)
    if (p.topic.size() >= 10 && p.topic.compare(p.topic.size() - 10, 10, "/telemetry") == 0) r.push_back(p);
  return r;
}
static void dump_payloads() {
  for (auto& p : telemetrias()) printf("PAYLOAD %s\n", p.payload.c_str());
}
static bool contem(const std::string& s, const char* sub) { return s.find(sub) != std::string::npos; }

static void inicio() { g_pin[PIN_PORTA] = LOW; g_pin[PIN_PIR] = LOW; g_analog = 2048; setup(); }

int main(int argc, char** argv) {
  std::string cen = argc > 1 ? argv[1] : "normal";
  srand(7);
  inicio();

  if (cen == "normal") {
    rodar_ms(3500);
    CHECK(mqtt.host == MQTT_HOST && mqtt.port == MQTT_PORT, "servidor MQTT configurado a partir de config.h");
    CHECK(mqtt.keepalive == MQTT_KEEPALIVE_S && mqtt.sockTimeout == MQTT_SOCKET_TIMEOUT_S, "keepalive e timeout configurados");
    CHECK(mqtt.conns.size() == 1, "conectou ao MQTT exatamente uma vez");
    auto& c = mqtt.conns[0];
    CHECK(c.will == std::string(MQTT_TOPIC_BASE) + "/" + ROOM_ID + "/" + DEVICE_ID + "/status", "LWT no topico /status");
    CHECK(c.qos == 1 && c.retain && c.willMsg == "offline", "LWT = 'offline', QoS1, retido");
    CHECK(c.id.rfind(std::string("casa-") + DEVICE_ID + "-", 0) == 0 && c.id.size() == strlen("casa-") + strlen(DEVICE_ID) + 5, "client id = casa-<device>-<4 hex>");
    CHECK(mqtt.pubs.size() >= 2 && mqtt.pubs[0].topic == c.will && mqtt.pubs[0].payload == "online" && mqtt.pubs[0].retained, "publica 'online' retido ao conectar");
    auto t = telemetrias();
    CHECK(t.size() >= 2, "telemetria publicada periodicamente (>=2 em 3,5 s)");
    CHECK(t[0].topic == std::string(MQTT_TOPIC_BASE) + "/" + ROOM_ID + "/" + DEVICE_ID + "/telemetry", "topico de telemetria <base>/<room>/<device>/telemetry");
    CHECK(contem(t[0].payload, "\"temp\":24.0") && contem(t[0].payload, "\"umid\":55.0") && contem(t[0].payload, "\"v\":1"), "JSON traz temp, umid e versao do esquema");
    CHECK(contem(Serial.buf, "S3NHA-DE-TESTE") == false, "senha MQTT nunca aparece no Serial");
    CHECK(contem(Serial.buf, "[AVISO]") == (std::string(MQTT_TOPIC_BASE) == TOPIC_BASE_PADRAO), "aviso de prefixo padrao somente quando o prefixo e o padrao");
    dump_payloads();
  }
  else if (cen == "ldr") {
    g_analog = 0;    rodar_ms(100); CHECK(atual.luz == 100, "LDR bruto 0 -> 100 % (invertido)");
    g_analog = 4095; rodar_ms(100); CHECK(atual.luz == 0,   "LDR bruto 4095 -> 0 %");
    g_analog = 2048; rodar_ms(100); CHECK(atual.luz >= 49 && atual.luz <= 51, "LDR bruto 2048 -> ~50 %");
  }
  else if (cen == "porta_presenca") {
    rodar_ms(3000);
    size_t antes = telemetrias().size();
    unsigned long t0 = g_now_ms;
    g_pin[PIN_PORTA] = HIGH;   // porta abre
    rodar_ms(400);
    auto t = telemetrias();
    CHECK(t.size() == antes + 1, "mudanca da porta publica imediatamente (sem esperar 2 s)");
    CHECK(contem(t.back().payload, "\"porta\":1") && (t.back().t - t0) <= 350, "payload porta=1 em <= 350 ms");
    g_pin[PIN_PIR] = HIGH;     // presenca
    rodar_ms(400);
    CHECK(contem(telemetrias().back().payload, "\"presenca\":1"), "mudanca de presenca publica imediatamente");
    // chaveamento rapido nao pode inundar o broker
    for (int i = 0; i < 20; i++) { g_pin[PIN_PORTA] ^= 1; rodar_ms(20); }
    auto u = telemetrias(); bool ok = true;
    for (size_t i = 1; i < u.size(); i++) if (u[i].t - u[i-1].t < EVENTO_INTERVALO_MIN_MS) ok = false;
    CHECK(ok, "intervalo minimo entre publicacoes respeitado sob chaveamento rapido");
    dump_payloads();
  }
  else if (cen == "dht") {
    rodar_ms(2500);
    CHECK(contem(telemetrias().back().payload, "\"temp\":24.0"), "leitura valida inicial");
    g_dht_t = NAN;                     // falha do sensor
    rodar_ms(2100);
    CHECK(contem(telemetrias().back().payload, "\"temp\":24.0"), "1a falha isolada mantem ultimo valor valido");
    rodar_ms(4200);
    CHECK(contem(telemetrias().back().payload, "\"temp\":null,\"umid\":null"), "falhas seguidas -> temp/umid = null");
    g_dht_t = 22.5f; rodar_ms(3000);
    CHECK(contem(telemetrias().back().payload, "\"temp\":22.5"), "recupera quando o sensor volta");
    g_dht_t = 85.0f; rodar_ms(6500);
    CHECK(contem(telemetrias().back().payload, "\"temp\":null"), "valor fora da faixa do DHT22 (85 C) e rejeitado");
    g_dht_t = 24.0f; g_dht_h = 120.0f; rodar_ms(6500);
    CHECK(contem(telemetrias().back().payload, "\"umid\":null"), "umidade > 100 % e rejeitada");
    dump_payloads();
  }
  else if (cen == "dht_sem_leitura_inicial") {
    g_dht_t = NAN;
    rodar_ms(6000);
    CHECK(contem(telemetrias().front().payload, "\"temp\":null"), "sem nenhuma leitura valida desde o boot: publica null (nunca NAN)");
    CHECK(!contem(telemetrias().front().payload, "nan"), "JSON nunca contem 'nan'");
    dump_payloads();
  }
  else if (cen == "mqtt_backoff") {
    mqtt.connectOk = false;
    rodar_ms(125000);
    unsigned long esperado[] = {1000, 2000, 4000, 8000, 16000, 30000, 30000, 30000};
    bool ok = mqtt.conns.size() >= 9;
    CHECK(ok, "continua tentando reconectar por mais de 2 min (9 tentativas)");
    bool gapsOk = true;
    for (size_t i = 1; i < 9 && i < mqtt.conns.size(); i++) {
      unsigned long gap = mqtt.conns[i].t - mqtt.conns[i-1].t;
      if (gap < esperado[i-1] || gap > esperado[i-1] + 40) { gapsOk = false; printf("   gap[%zu]=%lu esperado~%lu\n", i, gap, esperado[i-1]); }
    }
    CHECK(gapsOk, "backoff exponencial 1,2,4,8,16,30,30,30 s");
    CHECK(telemetrias().empty(), "nao publica enquanto desconectado");
    mqtt.connectOk = true; rodar_ms(31000);
    CHECK(mqtt.isUp && !telemetrias().empty(), "reconecta e volta a publicar quando o broker volta");
    unsigned long antes = mqtt.conns.size();
    mqtt.isUp = false;                       // simula queda
    rodar_ms(2000);
    CHECK(mqtt.conns.size() > antes && mqtt.isUp, "apos queda do broker, backoff reinicia em 1 s e reconecta");
  }
  else if (cen == "wifi") {
    rodar_ms(3000);
    int b0 = WiFi.beginCalls; size_t p0 = mqtt.pubs.size();
    WiFi.up = false; WiFi.connectOnBegin = false; mqtt.isUp = false;   // cai Wi-Fi e a sessao MQTT
    rodar_ms(40000);
    CHECK(WiFi.beginCalls - b0 >= 3, "tenta religar o Wi-Fi repetidamente (imediato, +15 s, +30 s)");
    CHECK(mqtt.pubs.size() == p0, "nao tenta publicar sem Wi-Fi");
    CHECK(mqtt.conns.size() == 1, "nao tenta MQTT sem Wi-Fi");
    WiFi.connectOnBegin = true; rodar_ms(20000);
    CHECK(WiFi.status() == WL_CONNECTED && mqtt.conns.size() == 2, "Wi-Fi volta e o MQTT reconecta");
    CHECK(mqtt.pubs.size() > p0 && mqtt.pubs[p0].payload == "online", "republica status 'online' apos reconectar");
    CHECK(!telemetrias().empty() && telemetrias().back().t > 43000, "telemetria retomada apos a recuperacao");
  }
  else if (cen == "json_pior_caso") {
    g_now_ms = 4294960000UL;       // perto do overflow do millis()
    g_dht_t = -40.0f; g_dht_h = 100.0f; g_analog = 0;
    g_pin[PIN_PORTA] = HIGH; g_pin[PIN_PIR] = HIGH;
    rodar_ms(3000);
    auto t = telemetrias();
    CHECK(!t.empty(), "publica mesmo perto do overflow de millis()");
    size_t maior = 0; for (auto& p : t) maior = std::max(maior, p.payload.size());
    printf("   maior payload: %zu bytes (JSON_MAX=%d)\n", maior, JSON_MAX);
    CHECK(maior < JSON_MAX, "pior caso cabe em JSON_MAX");
    CHECK(!contem(Serial.buf, "truncado"), "sem aviso de truncamento");
    dump_payloads();
  }
  else if (cen == "sem_usuario") {
    rodar_ms(1500);
    CHECK(mqtt.conns.size() == 1 && mqtt.conns[0].withUser == false, "MQTT_USER vazio -> conecta sem usuario");
    CHECK(mqtt.conns[0].will.size() > 0, "LWT configurado tambem sem usuario");
  }
  else { printf("cenario desconhecido\n"); return 2; }

  printf("%s\n", falhas ? "RESULTADO: FALHOU" : "RESULTADO: PASSOU");
  return falhas ? 1 : 0;
}
