# Instalação do zero

Tempo estimado: 15 minutos. Nenhum hardware é necessário.

## 1. Pré-requisitos

| Item | Como verificar | Observação |
|---|---|---|
| Node.js 18 ou superior (traz o `npm`) | `node -v` | <https://nodejs.org> |
| Git (apenas para clonar/publicar) | `git --version` | |
| Conta no Wokwi (gratuita) | — | <https://wokwi.com> |
| Telegram (opcional) | — | só para receber alertas |

## 2. Obter o projeto

```bash
git clone <URL-do-seu-repositorio> casa-inteligente
cd casa-inteligente
```

## 3. Node-RED

```bash
npm run setup     # instala as dependências em node-red/runtime e cria o .env
```

O `setup` cria o arquivo `.env` a partir do `.env.example`. **Edite o `.env`** (veja [configuracao.md](configuracao.md)). O mínimo é definir `MQTT_TOPIC_BASE` com um valor único.

```bash
npm start         # inicia o Node-RED com node-red/settings/settings.js
```

- Editor: <http://127.0.0.1:1880/>
- Dashboard: <http://127.0.0.1:1880/ui>

Para parar: `Ctrl+C`.

### Importar o fluxo (só na primeira vez)

Menu (☰) → **Import** → selecione `node-red/flows.json` → **Import** → **Deploy**.
Depois disso o Node-RED guarda tudo em `node-red/runtime/` (ignorado pelo Git); nas próximas vezes basta `npm start`.

> Por que importar em vez de apontar o arquivo direto? O Node-RED só lê credenciais de `flows_cred.json` (criptografado). Ao importar pelo editor, as referências `${MQTT_USER}` etc. são gravadas ali. Em teste, carregar `flows.json` diretamente como arquivo de fluxos **ignora** as credenciais embutidas (verificado).

## 4. Firmware / Wokwi

1. Crie um projeto no Wokwi com a placa **ESP32-S2 DevKitM-1** (ou abra um projeto vazio de ESP32 e cole o `diagram.json`).
2. Copie o conteúdo dos arquivos de `firmware/` para o projeto: `sketch.ino`, `config.h`, `diagram.json`, `libraries.txt`.
3. Crie o arquivo `secrets.h` no projeto (modelo: `secrets.example.h`) com **ao menos** `MQTT_TOPIC_BASE` igual ao do `.env`.
4. **Start**. Monitor serial esperado:

```
== Casa Inteligente ==
dispositivo: esp32-sala-01
topico: <seu-prefixo>/sala/esp32-sala-01/telemetry
[WiFi] (re)conectando...
[WiFi] conectado, IP 10.x.x.x
[MQTT] conectando em demo.tbmq.io:1883
[MQTT] conectado
[PUB] {"v":1,"temp":24.0,"umid":40.0,"luz":..,"presenca":0,"porta":0,"rssi":-..,"uptime":..}
```

Se aparecer `[AVISO] prefixo de topico padrao`, você ainda não definiu `MQTT_TOPIC_BASE` no `secrets.h`.

### Arduino IDE / PlatformIO (hardware real)

O arquivo precisa estar numa pasta com o mesmo nome do `.ino`: renomeie a pasta `firmware/` para `sketch/` (ou copie os arquivos para uma pasta `sketch/`). Instale as bibliotecas de `libraries.txt` e a placa ESP32 e **ajuste os pinos** em `config.h` (veja [firmware/README.md](../firmware/README.md)). Não testado em hardware.

## 5. Windows

Os scripts são em Node.js (multiplataforma), mas foram **testados apenas em Linux**. Se `npm run setup` falhar no Windows, execute manualmente em `node-red/runtime`: copie `node-red/package.json` para lá e rode `npm install`; depois `node node-red/runtime/node_modules/node-red/red.js -u node-red/runtime -s node-red/settings/settings.js` a partir da raiz do projeto.

## 6. Solução de problemas

| Problema | Solução |
|---|---|
| `npm run setup` falha | Verifique `node -v` ≥ 18 e a conexão com o npm |
| `Port in use` ao iniciar | Outro Node-RED já roda; feche-o ou mude `NODE_RED_PORT` |
| Editor pede login | Você definiu `NODE_RED_ADMIN_USER`; use o usuário e a senha cujo **hash** colocou no `.env` |
| Import falha: "unknown type" | Rode `npm run setup` (instala `node-red-dashboard` e `telegrambot`) e reinicie |
| `Encrypted credentials not found` | Normal na 1ª execução, antes do Import+Deploy |
| Wokwi não conecta ao broker | O Wokwi só acessa a internet pela rede `Wokwi-GUEST`; confira host/porta do broker |
| Mensagens chegam, mas o painel não muda | `DASHBOARD_DEVICE_ID` aponta para outro dispositivo |
| Gráficos vazios após reiniciar | Esperado: o histórico fica em memória (veja melhorias futuras) |
