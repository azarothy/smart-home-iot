# Node-RED

| Arquivo | Função |
|---|---|
| `flows.json` | Fluxo completo (importar uma vez no editor) |
| `package.json` | Dependências fixadas (versões testadas): `node-red`, `node-red-dashboard`, `node-red-contrib-telegrambot` |
| `settings/settings.js` | Configurações seguras (lê o `.env`, escuta em localhost, autenticação opcional) |
| `runtime/` | **Gerado** por `npm run setup` (ignorado pelo Git): dependências, fluxos em uso, credenciais criptografadas |

## Como usar

```bash
npm run setup && npm start        # da raiz do projeto
```

Importe `flows.json` (☰ → Import) e faça **Deploy**. Instruções completas: [`../docs/instalacao.md`](../docs/instalacao.md).

## Estrutura do fluxo (aba "Casa Inteligente")

1. **Entrada MQTT**: `inject` (ao iniciar) → *Montar assinaturas* → dois `mqtt in` dinâmicos (`telemetry` e `status`).
2. **Validação**: *Normalizar telemetria* / *Normalizar status* (tópico → `room`/`device`; faixas; descarta lixo).
3. **Conexão**: *Avaliar conexão* (LWT + tempo sem dados), verificada a cada 2 s.
4. **Regras**: *Regras de alerta* (estado por dispositivo; histerese; lembrete).
5. **Painel**: *Atualizar estado do painel* → template "Painel" (indicadores, alertas, eventos).
6. **Widgets**: planta, 3 medidores e 2 gráficos (apenas o dispositivo exibido).
7. **Telegram**: *Formatar e limitar* → `telegram sender`.

Variáveis de ambiente usadas: [`../docs/configuracao.md`](../docs/configuracao.md).

## Notas técnicas verificadas

- O `mqtt in` **não** expande `${VAR}` no tópico → assinatura dinâmica (e refeita após reconexão do broker).
- Credenciais `${MQTT_USER}`/`${MQTT_PASSWORD}`/`${TELEGRAM_BOT_TOKEN}` só funcionam quando o fluxo é **importado pelo editor**; carregar `flows.json` direto como arquivo de fluxos ignora as credenciais inline.
- Variável `${...}` inexistente **não** é trocada por vazio (o literal seria enviado); o `settings.js` define padrões para as usadas.
- Dashboard 1.x: o cartão do painel tem altura fixa (11 linhas) e as listas rolam por dentro; grupos de largura 6 para caber em celulares.

## Editar e versionar o fluxo

Alterações feitas no editor ficam em `runtime/` (não versionado). Para atualizar o repositório: ☰ → **Export** → *all flows* → *Formatted* → salve em `node-red/flows.json`. **Antes de commitar**: marque *Export* **sem** a opção de credenciais, rode `npm run validate` e confira `git diff`.
