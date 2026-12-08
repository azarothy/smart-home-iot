# Segurança

Este projeto será público no GitHub. Esta página explica o que protege seus dados e o que fazer se algo vazar.

## O que NUNCA vai para o repositório

| Arquivo | Conteúdo | Proteção |
|---|---|---|
| `.env` | senhas MQTT, token do Telegram, chat id, hashes | `.gitignore` |
| `firmware/secrets.h` | senha do Wi-Fi, credenciais MQTT, prefixo de tópicos | `.gitignore` |
| `node-red/runtime/` (inclui `flows_cred.json`, `.config.*.json`) | credenciais criptografadas, chave local | `.gitignore` |
| `*.pem`, `*.key`, `credentials*.json` | certificados/chaves | `.gitignore` |

Somente os **modelos** (`.env.example`, `secrets.example.h`) são versionados, com valores fictícios. O `flows.json` contém apenas referências (`${MQTT_PASSWORD}`), nunca o valor.

## Camadas de proteção do projeto

1. **Sem segredo no código**: firmware lê `secrets.h`; Node-RED lê variáveis de ambiente.
2. **Credenciais do Node-RED criptografadas** em `flows_cred.json` (`NODE_RED_CREDENTIAL_SECRET` ou chave local). O `settings.js` nunca usa `credentialSecret: false` (que gravaria em texto claro).
3. **Escuta apenas em `127.0.0.1`** por padrão; aviso no log se `NODE_RED_HOST` expuser o editor sem autenticação.
4. **Autenticação opcional** do editor e do dashboard (hash bcrypt).
5. **`functionExternalModules: false`**: nós `function` não carregam módulos npm arbitrários.
6. **Telemetria do Node-RED desligada** (`telemetry.enabled: false`).
7. **Dependências fixadas** em `node-red/package.json` (versões testadas).
8. **Validação das mensagens MQTT** antes de qualquer uso e limitador de mensagens do Telegram.
9. **`npm run validate`** varre o projeto atrás de tokens, senhas literais, nomes e identificadores pessoais.

## Broker público = dados públicos

O padrão do projeto é `demo.tbmq.io` (usuário `demo`, sem senha), um broker **de demonstração aberto**: qualquer pessoa que assine `#` ou adivinhe seu tópico lê — e **pode publicar** — dados falsos. Mitigações aqui implementadas e recomendadas:

- Prefixo de tópicos **longo e aleatório** (`openssl rand -hex 12`), tratado como segredo: não o publique em README, capturas de tela ou vídeo.
- Não coloque nomes ou endereços em `ROOM_ID`/`DEVICE_ID`.
- Para uso real: broker próprio (ex.: Mosquitto/EMQX/TBMQ) com **usuário e senha por dispositivo**, **ACL** por tópico e **TLS (porta 8883)**. Isto é apenas recomendação; não foi testado aqui. O firmware tem suporte experimental a TLS (`MQTT_USE_TLS`), que **somente compila** nos testes.
- O tráfego MQTT padrão (porta 1883) **não é criptografado**.

## Se um segredo vazou

Apagar o valor do código **não basta**: ele continua no histórico do Git e em *forks*/clones.

| Segredo | Ação |
|---|---|
| Token do bot Telegram | No @BotFather: `/revoke` (ou `/token` → revogar) e gere outro |
| Senha MQTT | Troque no broker; atualize `.env` e `secrets.h` |
| Senha do Wi-Fi | Troque no roteador |
| Prefixo de tópicos | Gere outro e atualize firmware e `.env` |
| Chat id do Telegram | Não é segredo de acesso, mas identifica você; evite publicar |

Se o segredo já foi **commitado**, além de revogar, remova do histórico (`git filter-repo` ou `BFG Repo-Cleaner`) e force o push; ou crie um repositório novo a partir da cópia limpa. Revogar vem primeiro: a limpeza do histórico não desfaz cópias já feitas.

## O que foi encontrado no projeto original

Veja [auditoria.md](auditoria.md). Em resumo: nome pessoal em tópico, `client_id` e `diagram.json`; link do projeto Wokwi no `wokwi-project.txt`; usuário `demo` embutido no firmware e no `flows.json`; placeholder de chat id no código. Nenhum token real nem senha foram encontrados nos arquivos enviados. O token do bot, se existir, ficava fora do `flows.json` (no `flows_cred.json` do Node-RED de origem, que não foi enviado): **revise e, por precaução, troque-o se esse arquivo já foi compartilhado**.

## Checklist antes de publicar

- [ ] `npm run validate` termina com `TUDO OK`
- [ ] `git status` não lista `.env`, `secrets.h`, `node-red/runtime/`, `*.zip`
- [ ] Nenhuma captura de tela mostra token, chat id, prefixo de tópico ou URL do bot
- [ ] Prefixo de tópicos do seu uso é **diferente** do que está no `.env.example`
- [ ] Se algum token foi usado em testes compartilhados, foi revogado
- [ ] Todos os autores concordam com a licença e com a publicação (e a instituição, se aplicável)
