# Relatório de auditoria

Escopo: arquivos enviados (`wokwi/` e `node-red/`, 5 arquivos). Método: leitura completa do código e execução do fluxo original num Node-RED real (4.1.18) com broker local, antes e depois das mudanças. O arquivo original foi preservado em um ZIP de backup fora do repositório.

Severidade: **Alta** = perda de alerta/dado, ou exposição; **Média** = fragilidade que causa falha em condições previsíveis; **Baixa** = inconsistência/boa prática.

## A. Erros e riscos encontrados

### Firmware (`sketch.ino`)

| # | Sev. | Problema | Correção |
|---|---|---|---|
| F1 | Alta | Leitura inválida do DHT22 → `delay(2000); return;`: **nada é publicado** (nem porta/presença). O dashboard congela no último valor e nenhum alerta indica a falha | Publica sempre; `temp`/`umid` = `null` após falhas seguidas; Node-RED alerta "sensor DHT22" |
| F2 | Alta | Sem *Last Will*/status: o Node-RED não tem como saber que o ESP32 caiu | LWT `offline` retido + `online` ao conectar; Node-RED também detecta por falta de telemetria |
| F3 | Média | Wi-Fi: `while(!connected) delay(500)` bloqueia para sempre e não há religação no laço | Máquina não bloqueante: retoma a tentativa a cada 15 s |
| F4 | Média | MQTT: `connect()` no `setup` sem checar retorno; no laço tenta a cada iteração (bloqueante) sem pausa | Tentativas com *backoff* exponencial 1→30 s, log com código de erro |
| F5 | Média | `client_id` fixo: dois ESP32 iguais se derrubam mutuamente no broker | Sufixo aleatório por boot |
| F6 | Média | Porta/presença só amostradas a cada 2 s | Publicação imediata na mudança (mín. 300 ms entre envios) |
| F7 | Alta (privacidade) | Apelido de uma integrante no tópico e no `client_id`, em **broker público** (tópico fixo, previsível, do tipo `<instituição>/<apelido>/casa/sala`) | Tópico `<base>/<room>/<device>/…` configurável, prefixo aleatório; aviso no serial se o padrão for mantido |
| F8 | Baixa | Usuário `demo` e host fixos no código | Tudo em `config.h`/`secrets.h` |
| F9 | Baixa | Um único tópico fixo: não escala para vários cômodos/dispositivos | Estrutura por cômodo/dispositivo, `v` no JSON |
| F10 | Baixa | `publish()` sem checar retorno; JSON sem checar truncamento; `isnan` sem checar faixa | Verificados; faixas do DHT22 validadas |
| F11 | Info | Pinos 6/7 só valem no ESP32-S2; no ESP32 clássico ligam à flash | Documentado em `config.h` e README |

### Node-RED (`flows.json`)

| # | Sev. | Problema | Correção |
|---|---|---|---|
| N1 | Alta | `if / else if` no alerta: com temperatura alta, o alerta de porta aberta **nunca** é enviado (mascaramento) | Regras independentes por estado |
| N2 | Alta | Sem estado: com temperatura alta, **cada mensagem (2 s)** gera alerta, contido por um `delay` "1 msg/min" em modo *drop* que também **descarta alertas diferentes** que chegam no mesmo minuto (por leitura do código; o mesmo mecanismo, no meu primeiro rascunho, descartou um alerta real durante os testes) | Alerta por transição + lembrete + normalização; limitador em janela (20/min) que só descarta acima do teto |
| N3 | Alta (privacidade) | Tópico com apelido pessoal; credenciais (`demo`) gravadas no `flows.json` | Referências `${VAR}`; nada sensível no arquivo |
| N4 | Média | `chat id` no código-fonte da função (`CHAT_ID = 123456789`) e limite fixo | Variáveis de ambiente |
| N5 | Média | Sem validação: payload não-objeto/`null` gera exceção/valores `undefined` nos widgets | Validação de tópico, JSON e faixas; descarte com aviso |
| N6 | Média | Sem indicação/alerta de ESP32 offline nem de falha de sensor | Painel + alertas (LWT e tempo sem dados) |
| N7 | Média | Bot do Telegram em *polling* contínuo mesmo só enviando mensagens | `updatemode: none` por padrão |
| N8 | Média | **Dependências do Node-RED não documentadas** (`node-red-dashboard`, `node-red-contrib-telegrambot`) | `node-red/package.json` com versões fixadas |
| N9 | Baixa | 17 nós com `z: "flow_casa"` mas a aba é `tab_flow` (ID inconsistente). **Medido:** o Node-RED 4.1.18 reatribui à única aba e o fluxo executa; porém é frágil com mais de uma aba/outras versões | IDs consistentes; validado por script |
| N10 | Baixa | Broker `wss://demo.tbmq.io:443/mqtt` com `port: 1883` e TLS desmarcado (campos contraditórios); o ESP32 usava TCP 1883. A porta WSS 443 do demo **não foi confirmada** na documentação consultada (que lista 1883/8883) e a rede do ambiente de teste não permitiu verificar | TCP, mesma porta do firmware, host/porta por variável |
| N11 | Baixa | Dashboard 1.x (`node-red-dashboard`) está sem manutenção oficial | Mantido por compatibilidade; migração listada como melhoria |
| N12 | Baixa | Nó `debug` ativo no tempo todo; histórico de apenas 10 min; sem gráfico separado de luz | Debug do bruto desligado; histórico 1 h; gráficos separados |

### Dados pessoais e identificadores

| Local | Conteúdo | Ação |
|---|---|---|
| `diagram.json` → `author` | Nome completo de uma integrante | Trocado por "Projeto Casa Inteligente" (o restante do arquivo é **idêntico**, verificado) |
| `wokwi-project.txt` | Link do projeto Wokwi da conta do autor | **Removido** (opcional: coloque o link no README se quiser) |
| `sketch.ino`, `flows.json` | apelido de uma integrante em tópico e `client_id` | Removido |
| `flows.json` | usuário `demo` inline | Removido (referência a variável) |
| `flows.json` | chat id `123456789` | Era um placeholder; agora variável |

Não foram encontrados tokens, senhas reais ou chaves nos arquivos enviados. O token do bot Telegram, se existir, ficava no `flows_cred.json` do Node-RED de origem (não enviado): **troque-o se esse arquivo já foi compartilhado**.

## B. Melhorias implementadas

Dashboard com painel por sensor e estado normal/atenção/alerta, planta (mantida), 3 medidores (luz é novo), 2 gráficos de 1 hora, log de eventos, indicador de conexão e "visto há"; alertas: temperatura alta (histerese), porta sem presença, porta aberta há muito tempo, falha do DHT22, variação brusca e ESP32 offline; Telegram com lembrete e normalização; reconexão Wi-Fi/MQTT; configuração por ambiente; esquema JSON versionado; scripts `setup`/`start`; documentação; testes.

**Funcionalidades originais preservadas:** leitura dos 5 campos, tópico MQTT com JSON, planta em SVG, medidores de temperatura e umidade, gráfico de temperatura/umidade, alerta de temperatura > 30 °C e de "porta aberta e ninguém na sala" via Telegram (agora com atraso de 10 s configurável para evitar falso positivo do PIR), nó auxiliar de chat id (desligado).

**Mudanças de comportamento a conhecer:** o alerta de porta sem presença exige 10 s (antes imediato); o painel exibe um dispositivo por vez; o gráfico mostra 1 h (antes 10 min) e a umidade tem gráfico próprio; o debug do payload bruto vem desligado.

## C. Arquivos

| Situação | Arquivos |
|---|---|
| **Criados** | `README.md`, `LICENSE`, `.gitignore`, `.env.example`, `package.json`, `docs/*.md` (5), `firmware/config.h`, `firmware/secrets.example.h`, `firmware/README.md`, `node-red/package.json`, `node-red/settings/settings.js`, `node-red/README.md`, `scripts/{setup.js,start.js,validate_project.py}`, `tests/**` |
| **Reescritos** | `firmware/sketch.ino` (de `wokwi/sketch.ino`), `node-red/flows.json` |
| **Modificados** | `firmware/diagram.json` (só o campo `author`), `firmware/libraries.txt` (mesmas 3 bibliotecas + comentário) |
| **Removidos** | `wokwi/wokwi-project.txt` (link da conta do autor; sem função na simulação). A pasta `wokwi/` virou `firmware/` |

## D. Resultado dos testes

Veja [tests/README.md](../tests/README.md). Em resumo, todos passaram: validação estática (30 verificações; 12 defeitos injetados foram detectados), firmware no host (10 cenários + 26 payloads válidos + 2 compilações extra), integração (13/13 mensagens na ordem) e verificações manuais com Chromium/Git.

Os testes **acharam e corrigiram** defeitos introduzidos durante o próprio trabalho: limitador `delay` que perdia alertas, alertas falsos de offline na inicialização, cartão do painel cortado em celular, latência de detecção de offline (5 s → 2 s), parser de `.env` com aspas + comentário, regex de token do validador.

## E. Não verificado

Compilação com o core ESP32 e execução no Wokwi; broker `demo.tbmq.io` e API real do Telegram; hardware físico; TLS do firmware (só compila); Windows/macOS.
