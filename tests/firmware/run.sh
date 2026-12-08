#!/usr/bin/env bash
# Compila o sketch.ino real contra stubs do Arduino e roda os cenários.
# Requer: g++ (C++17) e python3. NÃO substitui compilação com o core ESP32 nem teste no Wokwi/hardware.
set -u
cd "$(dirname "$0")"
OUT=$(mktemp -d)
SENTINELA='S3NHA-DE-TESTE-123'
FLAGS_A=(-std=c++17 -Wall -Wextra -Wno-unused-parameter -x c++ -I stubs -I ../../firmware
         "-DMQTT_PASSWORD=\"$SENTINELA\"" '-DMQTT_TOPIC_BASE="casa-teste-abc"')
FLAGS_B=(-std=c++17 -Wall -Wextra -Wno-unused-parameter -x c++ -I stubs -I ../../firmware '-DMQTT_USER=""')
rc=0
echo "### compilando (variante A: usuário+senha, prefixo próprio)"
g++ "${FLAGS_A[@]}" test_main.cpp -o "$OUT/a" 2>"$OUT/warn_a.txt" || { cat "$OUT/warn_a.txt"; exit 1; }
echo "### compilando (variante B: sem usuário, prefixo padrão)"
g++ "${FLAGS_B[@]}" test_main.cpp -o "$OUT/b" 2>"$OUT/warn_b.txt" || { cat "$OUT/warn_b.txt"; exit 1; }
echo "avisos do compilador: A=$(grep -c warning "$OUT/warn_a.txt") B=$(grep -c warning "$OUT/warn_b.txt")"
echo "### compilando (variante C: TLS habilitado — apenas compilação, comportamento TLS NÃO testado)"
g++ -std=c++17 -Wall -Wextra -Wno-unused-parameter -x c++ -I stubs -I ../../firmware -DMQTT_USE_TLS=1 '-DMQTT_CA_CERT="-----BEGIN CERTIFICATE-----\\nFICTICIO\\n-----END CERTIFICATE-----\\n"' -DMQTT_PORT=8883 test_main.cpp -o "$OUT/c" 2>"$OUT/warn_c.txt" && echo "ok: variante TLS compila (avisos: $(grep -c warning "$OUT/warn_c.txt"))" || { cat "$OUT/warn_c.txt"; rc=1; }
echo "### verificando que TLS sem certificado é recusado em tempo de compilação"
g++ -std=c++17 -x c++ -I stubs -I ../../firmware -DMQTT_USE_TLS=1 test_main.cpp -o "$OUT/d" 2>"$OUT/err_d.txt" && { echo "FALHA: deveria recusar"; rc=1; } || { grep -q "MQTT_CA_CERT" "$OUT/err_d.txt" && echo "ok: #error exige MQTT_CA_CERT"; }
for c in normal ldr porta_presenca dht dht_sem_leitura_inicial mqtt_backoff wifi json_pior_caso; do
  echo; echo "=== cenário: $c"; "$OUT/a" "$c" > "$OUT/$c.log"; r=$?
  grep -E "^(ok|FAIL|   )" "$OUT/$c.log"; [ $r -ne 0 ] && rc=1
  grep '^PAYLOAD ' "$OUT/$c.log" | sed 's/^PAYLOAD //' >> "$OUT/payloads.txt"
done
echo; echo "=== cenário: sem_usuario (variante B)"; "$OUT/b" sem_usuario > "$OUT/su.log"; r=$?; grep -E "^(ok|FAIL)" "$OUT/su.log"; [ $r -ne 0 ] && rc=1
echo; echo "=== cenário: normal (variante B, aviso de prefixo padrão)"; "$OUT/b" normal > "$OUT/nb.log"; r=$?; grep -E "^(ok|FAIL)" "$OUT/nb.log"; [ $r -ne 0 ] && rc=1
echo; echo "=== validando TODOS os payloads publicados como JSON do esquema v1"
python3 - "$OUT/payloads.txt" <<'PY' || rc=1
import json, sys
n=0; ruins=0
for linha in open(sys.argv[1]):
    linha=linha.strip()
    if not linha: continue
    n+=1
    try:
        d=json.loads(linha)
        assert set(d)=={"v","temp","umid","luz","presenca","porta","rssi","uptime"}, set(d)
        assert d["v"]==1
        assert d["temp"] is None or -40<=d["temp"]<=80
        assert d["umid"] is None or 0<=d["umid"]<=100
        assert 0<=d["luz"]<=100 and d["presenca"] in (0,1) and d["porta"] in (0,1)
        assert isinstance(d["rssi"],int) and isinstance(d["uptime"],int)
    except Exception as e:
        ruins+=1; print("INVÁLIDO:",linha,e)
print(f"{n} payloads verificados, {ruins} inválidos")
sys.exit(1 if ruins else 0)
PY
echo; [ $rc -eq 0 ] && echo "TUDO PASSOU" || echo "HOUVE FALHAS"
exit $rc
