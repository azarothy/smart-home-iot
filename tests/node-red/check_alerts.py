#!/usr/bin/env python3
"""Confere a sequência EXATA de mensagens que o Telegram (simulado) recebeu no cenário de alertas."""
import json, sys
esperado = [
 "Variação brusca de temperatura: 24.0 → 31.5",
 "Temperatura alta: 31.5 °C (limite 30 °C)",
 "Normalizado: Temperatura voltou ao normal",
 "Porta aberta e ninguém na sala",
 "Normalizado: Porta fechada ou presença detectada",
 "Porta aberta há mais de 6 s",
 "Normalizado: Porta fechada",
 "Sensor DHT22 sem leitura válida",
 "Normalizado: Sensor DHT22 voltou a responder",
 "ESP32 offline (sem telemetria há mais de 6 s)",
 "Normalizado: ESP32 voltou a se comunicar",
 "ESP32 offline (broker informou desconexão (LWT))",
 "Normalizado: ESP32 voltou a se comunicar",
]
msgs = [json.loads(l) for l in open(sys.argv[1]) if l.strip()]
token, chat = sys.argv[2], sys.argv[3]
ok = True
print(f"{len(msgs)} mensagens recebidas; esperado {len(esperado)}")
for i, (m, e) in enumerate(zip(msgs, esperado), 1):
    bate = e in m["text"] and m["token"] == token and str(m["chat_id"]) == chat and "[sala/esp32-sala-01]" in m["text"]
    print(("ok   " if bate else "FALHA"), i, m["text"])
    ok &= bate
if len(msgs) != len(esperado):
    ok = False
    for m in msgs[len(esperado):]: print("EXTRA", m["text"])
    for e in esperado[len(msgs):]: print("FALTOU", e)
print("RESULTADO:", "PASSOU" if ok else "FALHOU")
sys.exit(0 if ok else 1)
