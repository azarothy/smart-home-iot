#!/usr/bin/env python3
"""Validação estática do projeto (não precisa de hardware, internet nem Node-RED).

Confere: JSON válidos; pinos do sketch x diagram.json; topicos firmware x Node-RED; campos do JSON;
variáveis de ambiente usadas no fluxo x .env.example; IDs/fios do flows.json; sintaxe das funções JS
(se o Node estiver instalado); varredura de segredos e de dados pessoais; presença do .gitignore.
Uso:  python3 scripts/validate_project.py        (código de saída 0 = tudo ok)
"""
import json, re, subprocess, sys, shutil
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
ok_total = True
def ok(c, msg, det=""):
    global ok_total
    print(("[ok]    " if c else "[FALHA] ") + msg + (f"  -> {det}" if det and not c else ""))
    ok_total &= bool(c)
def aviso(msg): print("[aviso] " + msg)
def ler(p): return (RAIZ / p).read_text(encoding="utf-8")

# ---------- 1) JSON válidos ----------
diagrama = flows = None
for nome in ["firmware/diagram.json", "node-red/flows.json", "node-red/package.json", "package.json"]:
    try: dado = json.loads(ler(nome)); ok(True, f"JSON válido: {nome}")
    except Exception as e: ok(False, f"JSON válido: {nome}", e); dado = None
    if nome.endswith("diagram.json"): diagrama = dado
    if nome.endswith("flows.json"): flows = dado

# ---------- 2) pinos: config.h x diagram.json ----------
cfg = ler("firmware/config.h")
pinos = {m[0]: int(m[1]) for m in re.findall(r"#define\s+(PIN_\w+)\s+(\d+)", cfg)}
if diagrama:
    ligacoes = [c[:2] for c in diagrama["connections"]]
    def ligado(parte, gpio): return any(
        (f"esp:{gpio}" in c and any(x.startswith(parte + ":") for x in c)) for c in ligacoes)
    esperado = {"PIN_LUZ": "ldr1", "PIN_DHT": "dht1", "PIN_PIR": "pir1", "PIN_PORTA": "sw1"}
    partes = {p["id"] for p in diagrama["parts"]}
    for pino, parte in esperado.items():
        existe = parte in partes
        ok(existe and ligado(parte, pinos[pino]), f"{pino}=GPIO{pinos[pino]} ligado a '{parte}' no diagram.json")
    ok(len(set(pinos.values())) == len(pinos), "nenhum pino repetido em config.h")
    ok(any("esp32-s2" in p["type"] for p in diagrama["parts"]), "diagram.json usa ESP32-S2 (pinos 6/7 livres)")
    ok(diagrama.get("author", "") == "Projeto Casa Inteligente", "diagram.json sem nome pessoal no campo author", diagrama.get("author"))

# ---------- 3) tópicos e campos: firmware x Node-RED ----------
sk = ler("firmware/sketch.ino")
fw_topicos = set(re.findall(r'"%s/%s/%s/(\w+)"', sk))
ok(fw_topicos == {"telemetry", "status"}, "firmware publica exatamente os tópicos telemetry e status", fw_topicos)
if flows:
    fns = {n["id"]: n for n in flows if n["type"] == "function"}
    fn_assina = fns["fn_assinaturas"]["func"]
    nr_topicos = set(re.findall(r'"/\+/\+/(\w+)"', fn_assina))
    ok(nr_topicos == fw_topicos, "Node-RED assina os mesmos sufixos de tópico do firmware", nr_topicos)
    ok('"%s/%s/%s/' in sk and "+/+" in fn_assina, "estrutura <base>/<room>/<device>/<tipo> coincide")
    campos_fw = set(re.findall(r'\\"(\w+)\\":', sk))
    campos_nr = set(re.findall(r'd\.(temp|umid|luz|presenca|porta|rssi|uptime)\b', fns["fn_norm_tel"]["func"]))
    ok({"temp", "umid", "luz", "presenca", "porta", "rssi", "uptime"} <= campos_fw, "firmware envia todos os campos do esquema v1", campos_fw)
    ok(campos_fw - {"v"} == campos_nr, "campos enviados pelo firmware == campos lidos pelo Node-RED", (campos_fw, campos_nr))
    ok('"online"' in sk and '"offline"' in sk and "online" in fns["fn_norm_status"]["func"] and "offline" in fns["fn_norm_status"]["func"],
       "payloads de status (online/offline) coincidem")

# ---------- 4) integridade do flows.json ----------
if flows:
    ids = [n["id"] for n in flows]; S = set(ids)
    ok(len(ids) == len(S), "IDs de nós únicos")
    abas = {n["id"] for n in flows if n["type"] == "tab"}
    ok(len(abas) >= 1, "há ao menos uma aba")
    ok(all(n["z"] in abas for n in flows if "z" in n), "todo nó tem z apontando para uma aba existente (bug original corrigido)")
    ok(all(t in S for n in flows for w in n.get("wires", []) for t in w), "todos os fios apontam para nós existentes")
    refs_ok = all(n[k] in S for n in flows for k in ("group", "tab", "bot") if k in n) and \
              all(n["broker"] in S for n in flows if n["type"] in ("mqtt in", "mqtt out"))
    ok(refs_ok, "referências group/tab/bot/broker válidas")
    ok(len({n["id"] for n in flows if n["type"] == "mqtt-broker"}) == 1, "um único broker MQTT configurado")
    # variáveis de ambiente: usadas x documentadas
    usadas = set(re.findall(r'env\.get\("(\w+)"\)|num\("(\w+)"', json.dumps(flows, ensure_ascii=False).replace('\\"', '"')))
    usadas = {a or b for a, b in usadas}
    usadas |= set(re.findall(r"\$\{(\w+)\}", json.dumps(flows)))
    doc = set(re.findall(r"^#?\s*([A-Z][A-Z0-9_]+)=", ler(".env.example"), re.M))
    ok(usadas <= doc, "toda variável usada no fluxo está documentada em .env.example", usadas - doc)
    # sintaxe JS
    if shutil.which("node"):
        js = "const d=require(process.argv[1]);let ruim=0;for(const n of d){if(n.type==='function'){try{new Function('msg','env','flow','node','global','context',n.func)}catch(e){ruim++;console.log(n.id,e.message)}}}process.exit(ruim?1:0)"
        r = subprocess.run(["node", "-e", js, str(RAIZ / "node-red/flows.json")], capture_output=True, text=True)
        ok(r.returncode == 0, "sintaxe JavaScript de todos os nós function", r.stdout)
    else: aviso("node não encontrado: sintaxe JS das funções NÃO verificada")
    # nada de segredo gravado no fluxo
    cred = [(n["id"], n["credentials"]) for n in flows if "credentials" in n]
    ok(all(re.fullmatch(r"\$\{\w+\}", str(v)) for _, c in cred for v in c.values()),
       "credenciais no flows.json são apenas referências ${VAR}", cred)

# ---------- 5) bibliotecas ----------
libs = {l.strip() for l in ler("firmware/libraries.txt").splitlines() if l.strip() and not l.startswith("#")}
incs = set(re.findall(r"#include\s+<(\w+)\.h>", sk))
ok({"PubSubClient", "DHT"} <= incs and {"PubSubClient", "DHT sensor library", "Adafruit Unified Sensor"} <= libs,
   "libraries.txt cobre os #include do sketch (PubSubClient, DHT + dependência Adafruit)")

# ---------- 6) segredos e dados pessoais ----------
PROIBIDOS = [r"Gabriella", r"Cortezia", r"\bGABI\b", r"GABI_E_EDU", r"Gabi", r"Munhos", r"Gua[rn]á",
             r"\bEduardo\b", r"Matias\s*Machline", r"Dar[ií]o\s*Gl[oó]ria", r"fmm/", r"wokwi\.com/projects/\d+"]
PADROES_SEGREDO = {
    "token Telegram": r"\b\d{8,10}:[A-Za-z0-9_-]{30,}\b",
    "chave privada": r"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----",
    "AWS key": r"AKIA[0-9A-Z]{16}",
    "GitHub token": r"gh[pousr]_[A-Za-z0-9]{30,}",
    "atribuição de senha literal": r"""(?i)\b(?:password|passwd|senha|secret|token)\b["']?\s*[:=]\s*["'][^"'$\s{][^"']{5,}["']""",
    "bcrypt hash": r"\$2[aby]\$\d\d\$[./A-Za-z0-9]{53}",
}
IGNORAR = {".git", "node_modules", "runtime", "__pycache__"}
achados = []
for arq in RAIZ.rglob("*"):
    if not arq.is_file() or any(p in IGNORAR for p in arq.parts) or arq.suffix in {".png", ".jpg", ".zip", ".bin"}: continue
    rel = arq.relative_to(RAIZ)
    if str(rel) == "scripts/validate_project.py": continue          # contém os próprios padrões
    try: txt = arq.read_text(encoding="utf-8")
    except Exception: continue
    for pat in PROIBIDOS:
        if re.search(pat, txt): achados.append((str(rel), "dado pessoal/identificador", pat))
    for nome, pat in PADROES_SEGREDO.items():
        for m in re.finditer(pat, txt):
            trecho = m.group(0)
            if re.search(r"(?i)exemplo|fict[ií]cio|teste|fake|0123456789abcdef|SEU|SUA|seu-|sua-|nome|xxxx|change|troque|placeholder", trecho): continue
            achados.append((str(rel), nome, trecho[:40]))
ok(not achados, "varredura de segredos e dados pessoais em todos os arquivos", achados)
ok(not (RAIZ / ".env").exists(), "não existe .env real na árvore do projeto")
ok(not (RAIZ / "firmware/secrets.h").exists(), "não existe firmware/secrets.h real na árvore")
ok((RAIZ / ".gitignore").exists() and all(x in ler(".gitignore") for x in [".env", "secrets.h", "flows_cred", "node_modules", "node-red/runtime"]),
   ".gitignore cobre .env, secrets.h, flows_cred, node_modules e node-red/runtime")

print("\nRESULTADO:", "TUDO OK" if ok_total else "HÁ FALHAS")
sys.exit(0 if ok_total else 1)
