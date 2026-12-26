# 02 — Verificação da exploração

Feita em 26/12/2026 sobre `01-exploracao.md`. Abri a fonte de cada uma das 48 afirmações. Nenhuma conta, chave ou aparelho foi usado.

**Selos:** CONFIRMADO = a fonte diz isso (não quer dizer que funciona na sua campainha). PARCIAL = verdade incompleta ou mal aplicada. REFUTADO = a fonte diz o contrário. NÃO VERIFICÁVEL = não deu para abrir.
**INFERÊNCIA** = raciocínio meu. **SONDAGEM** = pedido que fiz aos servidores da Tuya sem chave, ou com o texto inválido `invalid`, só para ver se o endereço existe.

## 1. Veredito sobre a combinação recomendada

**A combinação se mantém, com mudanças.** Não achei delírio na base: a API `sk-` é da Tuya e está no ar. Mas toque e foto continuam sem prova para *esta* campainha.

| Parte | Veredito |
|---|---|
| Luzes e tomadas pela rota I | **Pode construir.** Contrato documentado e endereços ativos. Falta testar com chave real |
| Toque pelo WebSocket da rota I | **Só teste.** Nenhum documento da rota I cita campainha |
| Toque por automação do app (rota H) | **Mais promissor do que o explorador disse, e varia por modelo** (seção 2) |
| Foto pela rota I | **Só teste.** Documentada para "IPC cameras"; nada sobre bateria |
| Foto pela rota D | **Reserva frágil.** Receita de fórum, exige projeto na nuvem e receber a mensagem do toque |
| Vídeo ao vivo | **Não prometer.** Correto |

### O que precisa mudar

1. **Toque: testar automação e WebSocket no mesmo dia**, sem tratar a automação como plano B improvável.
2. **Testar um atalho antes de instalar o TuyaOpen (INFERÊNCIA).** Se a automação puder ligar um interruptor virtual ou uma tomada que você já tem, a mudança dele deve chegar pelo WebSocket da rota I. Isso evitaria licença, segundo firmware e segunda conexão. Desconhecido: se um aparelho virtual aparece na rota I.
3. **Não embarcar H e I juntas na primeira versão.** A memória não foi medida com as duas (seção 3).
4. **Tratar chave vencida como situação normal**, com tela para trocar a chave. A validade não é publicada.
5. **Ler o data center pela chave**, nunca supor "Brasil = oeste".
6. **Aceitar dois nomes de status na foto**: os documentos da própria Tuya divergem (seção 6.5).

## 2. Erros e omissões do explorador

1. **"Condição 'alguém tocou' nas automações: nenhuma fonte" está errado.** Há fontes, nenhuma oficial, e elas se contradizem:
   - A favor: em [tuya-home-assistant #673](https://github.com/tuya/tuya-home-assistant/issues/673), o autor (nov/2021), com uma campainha **a bateria** ("电池门铃-v300"), diz que dá para criar automações no app com esses eventos. Outro usuário (set/2022) descreve "create an automation : when doorbell button is press" ligando um interruptor virtual.
   - A favor: [fórum HA 592084](https://community.home-assistant.io/t/listening-on-tuya-doorbell-ring-into-a-webhook/592084) (nov/2023): "Everytime the doorbell is pressed, the socket is switched on and off after 30 sec."
   - A favor, fonte fraca: o blog do vendedor [Anjielo](https://anjielo.com/blogs/news/how-to-achieve-automatic-door-opening-light-control-with-anjielo-video-doorbell-a-perfect-solution-based-on-tuya-and-home-assistant) cita a condição "Doorbell is pressed", sem data nem modelo.
   - Contra, na mesma #673: "I have no triggers available to do automations on that" (set/2022); "The app is not detecting the press" (GNCC GT1, mai/2025); e ago/2025: "seems to work only for some Tuya doorbells".
   - Contra: [fórum HA 128598](https://community.home-assistant.io/t/got-a-new-tuya-door-bell/128598?page=2) (abr/2021): não aparece nas condições.
2. **O relato C12 não fala da rota I.** O post 32 trata de `/v1.0/cameras/${deviceId}/actions/capture`, da API clássica. Não prova nada contra `end-user/ipc/.../capture`.
3. **Existe endereço Pulsar no leste dos EUA:** `pulsar+ssl://mqe-ueaz.tuyaus.com:7285/`, na mesma página citada em C28.
4. **O erro 1010 não significa só "vencida".** SONDAGEM: sem chave alguma, a resposta também é 1010 "token invalid".
5. **Faltou o endpoint de estado:** `GET /v1.0/end-user/devices/{device_id}/detail` (seção 6.3).
6. **Contradição não avisada:** o `SKILL.md` anuncia captura de foto e também lista como não suportado "Image operations — Retrieve or push images from/to devices". Provavelmente são coisas diferentes, mas o texto não explica.

## 3. Pontos que a arquitetura precisa considerar

**A API `sk-` é mesmo da Tuya?** Sim.
- O repositório está na organização `tuya` do GitHub, com domínio `tuya.com` verificado, e os commits são de `@tuya.com`.
- O site oficial [tuya.ai/developer](https://tuya.ai/developer) aponta para [tuya/tuya-smart-control-cli](https://github.com/tuya/tuya-smart-control-cli) e para o ClawHub do mesmo autor. [tuya.ai/developer/docs](https://tuya.ai/developer/docs) descreve os mesmos endpoints.
- SONDAGEM (oeste): `devices/all`, `capture/allocate` e `capture/resolve` respondem 1010 ("token invalid"); um caminho inventado responde 1108 ("uri path invalid"). As rotas existem em produção. O leste foi testado só em `devices/all`, com o mesmo resultado.

**Como obter a chave.** A documentação só diz "tuya.ai". Um usuário relata: entrar com o app ou Google e abrir "More" → "API key management"; o menu já mudou de lugar ([tuya_cloud_ha_bridge #4](https://github.com/tuya/tuya_cloud_ha_bridge/issues/4), out/2026). Não confirmei com login. **Entrar com a mesma conta do app onde os aparelhos estão.** Não achei documento dizendo se Smart Life e Tuya servem igualmente.

**Brasil.**
- Uma tabela oficial antiga (2023) põe o Brasil no oeste; a de 25/11/2025 move para o leste, mas trata de **apps OEM novos**. Nenhuma fala da sua conta Smart Life.
- A rota I atende os dois: `AZ` (oeste) e `UE` (leste).
- Outra ferramenta oficial, a `tuya_cloud_ha_bridge`, só aceita AY, AZ, EU, IN e SG. Quatro usuários relatam "The region of this API key is not supported". Não afeta a rota I, mas mostra que o leste é menos coberto.

**"Trial phase".** Vale para todos os endpoints: "rate limits, call quotas, and other usage restrictions", sem números. A página inicial oferece "Get API Key Free". Pode mudar sem aviso.

**"Server-side only".** Texto do repositório: "The WebSocket client must run on a backend server. Never connect from a browser or mobile app". O motivo dado é não expor a chave. A versão da própria Tuya para a plataforma Muse descreve o ouvinte como processo para "an always-on host (a Linux gadget)". INFERÊNCIA: um painel fixo em casa respeita a intenção se a chave não sair dele, mas não há autorização explícita.

**Termos** ([tuya.ai/policies/service](https://tuya.ai/policies/service), vigentes desde 20/12/2025). Só "private, non-commercial use". Procurei por palavras-chave e não achei proibição a cliente próprio. Não é parecer jurídico.

**Chave na memória do ESP.** INFERÊNCIA: sem criptografia de flash, quem levar o painel lê a chave. Não achei como restringir permissões nem documentação de revogação. Conferir a revogação na tela da chave antes de gravar.

**Memória (rota H).** O total de ~232 KB foi medido no S3 com WiFi, BLE e DPs, **sem** tela, sem LVGL e sem outra conexão TLS. O próprio README avisa que reconexão e OTA usam mais. Coexistência com a rota I: **não demonstrada**. A placa JC3248W535 não está entre as placas do TuyaOpen; o driver de tela seria por nossa conta.

**Campainha a bateria dormindo.** [HA #194025](https://github.com/home-assistant/core/issues/194025) (nov/2026): numa campainha Tuya a bateria, a alocação de **vídeo** falha, provavelmente por estar dormindo. É outro endpoint, mas o mesmo risco vale para a foto.

**Certificados.** SONDAGEM: REST usa DigiCert/RapidSSL; WebSocket usa Amazon. São autoridades públicas. INFERÊNCIA: o pacote de certificados do ESP-IDF deve bastar. Não desligar a verificação.

## 4. O que fazer com isso

### Pode construir em cima disso
- Rota I para listar, ler estado e controlar `bool`, `enum`, número e texto.
- Escolha dos endereços pelo prefixo da chave.
- WebSocket para mudanças de luzes e tomadas e online/offline.
- Tela de toque independente da foto: som na hora, imagem depois.
- JPEG VGA *baseline* no S3.
- Três interfaces isoladas (`controle`, `evento_de_toque`, `imagem`) e um painel principal que fala com a nuvem.

### Só com teste no aparelho
- Toque pelo WebSocket: código, formato e atraso.
- "Tocou" como condição de automação no app.
- Aparelho virtual visível na rota I.
- `capture` com a campainha acordada e dormindo; tamanho da foto e se o JPEG é *baseline*.
- Validade da chave, cota e conexões simultâneas.
- Memória com LVGL, WebSocket TLS e pedido HTTPS ao mesmo tempo.
- Se luzes e tomadas são Tuya WiFi, e a versão do protocolo local.
- Rota D no seu modelo, e se exige plano de nuvem pago (nenhuma fonte responde).

### Descartar
- Vídeo ao vivo como função prometida.
- Consultar a nuvem sem parar para detectar o toque.
- Cliente Pulsar dentro do ESP32.
- Controle local da campainha a bateria.
- Home Assistant Core no Xiaomi como base.
- C12 como argumento contra a foto da rota I.
- Data center fixo no código.

## 5. As 48 afirmações

Placar: **42 CONFIRMADO, 6 PARCIAL, 0 REFUTADO, 0 NÃO VERIFICÁVEL.** Fora da lista numerada, a frase "nenhuma fonte" sobre a condição de toque foi **refutada**.

Confiança: **A** oficial ou código da própria origem; **B** projeto de terceiros; **C** relato de usuário; **D** vendedor. `oc` = `https://github.com/tuya/tuya-openclaw-skills/blob/master` (commit 5be0835, 30/10/2026).

| # | Veredito | Fonte aberta | Conf. / data | Observação |
|---|---|---|---|---|
| C1 | CONFIRMADO | `oc/README.md` | A, out/2026 | "official AI Agent skill… built on Tuya's 2C end-user APIs" |
| C2 | CONFIRMADO | tuya.ai/developer/docs | A, lida hoje | Mesmos endpoints; exemplo de status da foto diverge |
| C3 | CONFIRMADO | `oc/tuya-smart-control/SKILL.md` | A | Vale só para REST |
| C4 | CONFIRMADO | `…/references/api-conventions.md` | A | São 7 regiões |
| C5 | CONFIRMADO | `…/references/device-control.md`, `device-query.md` | A | A listagem está no segundo arquivo. Faltou `detail` |
| C6 | CONFIRMADO | `…/references/device-message.md` | A | Só esses dois eventos; campainha não é citada |
| C7 | CONFIRMADO | `…/scripts/tuya_device_mq_client.py` | A | A CLI oficial faz igual |
| C8 | CONFIRMADO | `…/references/ipc-cloud-capture.md` | A | Documentado; não testado em campainha |
| C9 | CONFIRMADO | `…/SKILL.md` | A | |
| C10 | CONFIRMADO | esp-protocols, `esp_websocket_client.h` | A | Cada cabeçalho termina com `\r\n` |
| C11 | CONFIRMADO | esp_new_jpeg 1.0.2 | A | Saída RGB565; sem contar rede e tela |
| C12 | **PARCIAL** | Fórum HA, post 32 | C, 07/02/2026 | Citação real, **outra API** (`/v1.0/cameras/…/actions/capture`) |
| C13 | CONFIRMADO | `oc/README.md` | A | Sem números |
| C14 | **PARCIAL** | `…/references/error-handling.md` | A | Mensagem é "token invalid"; também ocorre sem chave |
| C15 | CONFIRMADO | tuya.ai/developer/docs | A | Ver seção 3 |
| C16 | CONFIRMADO | `ipc-cloud-capture.md` §5 | A | Mais 3 tentativas a cada 3 s após os 30 s |
| C17 | CONFIRMADO | TuyaOpen `README.md` (606fd12) | A, 24/12/2026 | A sua placa não está na lista |
| C18 | CONFIRMADO | TuyaOpen-Core `README.md` (d67fa73) | A, 25/12/2026 | Medido no **S3**, sem tela nem P2P |
| C19 | CONFIRMADO | tuyaopen.ai, guia ESP-IDF | A | v6.2 ou mais nova não serve. O exemplo fica em outro repositório |
| C20 | CONFIRMADO | developer.tuya.com, `scenario` | A, 24/09/2024 | Vale para o **seu** produto, não para a campainha |
| C21 | CONFIRMADO | HA `tuya/event.py` | A, ramo dev | Comentário do código do HA, não da Tuya |
| C22 | CONFIRMADO | TuyaOpen-Core, `tuya_ipc_media_stream.h` | A | "Não recebe vídeo" é inferência |
| C23 | CONFIRMADO | tuyaopen.ai/pricing | A | As 2 grátis são para teste/desenvolvimento; prazo não citado |
| C24 | CONFIRMADO | lsc-doorbell-event-bridge (0847e09) | B, 06/08/2026 | A foto desse projeto vem da **câmera do HA**, não de `files` |
| C25 | **PARCIAL** | Fórum HA, posts 5, 13, 23–32 | C, 2022–2026 | Lido por extrator (texto bruto: 403). A receita de decifrar é do post 24, que avisa: "there could be different cyphers used". Validade vem dos posts 5 e 13 |
| C26 | CONFIRMADO | [voltampgear.shop](https://voltampgear.shop/shop/cameras/tuya-wifi-video-doorbell-wireless-hd-camera-ir-alarm-security-smart-home-door-bell-wifi-intercom-for-home/) | D, sem data | **URL encontrada.** O SKU menos 2^51 dá exatamente 1005005492314374, o seu anúncio (INFERÊNCIA). A página diz que a plataforma é Tuya/Smart Life. Dados técnicos não confiáveis |
| C27 | CONFIRMADO | tuya-device-sharing-sdk, `mq.py` | A, 20/08/2026 | |
| C28 | **PARCIAL** | developer.tuya.com, `integrate-mq` | A | Pulsar modificado: certo. "Sem endereço leste": errado |
| C29 | CONFIRMADO | developer.tuya.com, `membership-service` | A, 28/07/2026 | Números atuais |
| C30 | CONFIRMADO | developer.tuya.com, `new-singnature` | A | Sem token, a fórmula omite `access_token` |
| C31 | **PARCIAL** | tuya-home-assistant, `regions_dataCenters.md` | A, desatualizada (2023) | Pode não valer para conta nova |
| C32 | **PARCIAL** | developer.tuya.com, `oem-app-data-center-distributed` | A | Fala de **apps OEM**; não menciona Smart Life |
| C33 | CONFIRMADO | LynkTuyaLocal (43d18da) | B, 17/10/2026 | Projeto pequeno |
| C34 | CONFIRMADO | tinytuya `README.md` | B, 23/12/2026 | |
| C35 | CONFIRMADO | Mesmo README | B | Generalização |
| C36 | CONFIRMADO | Mesmo README | B | Exemplos são sensores |
| C37 | CONFIRMADO | developer.tuya.com, `webrtc` | A | Pressupõe aparelho compatível |
| C38 | CONFIRMADO | go2rtc `internal/tuya/README.md` | B, 22/12/2026 | A restrição é só da "Smart API" |
| C39 | CONFIRMADO | esp_h264 1.4.1 | A | |
| C40 | CONFIRMADO | TuyaOpen-Core, `tuya_ipc_media.h` | A | Constante existe; não prova o codec da campainha |
| C41 | CONFIRMADO | go2rtc `pkg/tuya/interface.go` | B | Nenhuma menção a MJPEG na pasta |
| C42 | CONFIRMADO | tuya_project_cloud `README.md` | B, 22/12/2026 | Vale para alguns modelos |
| C43 | CONFIRMADO | go2rtc `pkg/tuya/mqtt.go` | B | O conteúdo é o CRC32 da `localKey` |
| C44 | CONFIRMADO | Blog do Home Assistant | A, 22/05/2025 | Uso continua possível, sem suporte |
| C45 | CONFIRMADO | HA `pyproject.toml` | A, ramo dev | |
| C46 | CONFIRMADO | HA `tuya/camera.py` | A, ramo dev | |
| C47 | CONFIRMADO | Termux:API, `NotificationListAPI.java` | A | Também devolve `content` e `when` |
| C48 | CONFIRMADO | Fórum HA, post 10 | C, 05/01/2023 | Um usuário; lido por extrator |

**Atualização sobre o teste grátis (rotas A, B, C e D):** o [README do TinyTuya](https://github.com/jasonacox/tinytuya) (dez/2026) diz que o IoT Core grátis vence em **um mês** e que a extensão pede questionário, com opções de 1, 3 ou 6 meses. Não dá para "configurar e esquecer".

## 6. Contrato da API (rota I)

Copiado das fontes. **"Não especificado" quer dizer: não inventar; medir com a chave real.**

### 6.1 Endereços
Fonte: `oc/tuya-smart-control/references/api-conventions.md` e `device-message.md`

A chave tem o formato `sk-<PREFIX><rest>`. O prefixo são as duas letras após `sk-`.

| Prefixo | REST | WebSocket |
|---|---|---|
| AY | `https://openapi.tuyacn.com` | `wss://wsmsgs.tuyacn.com` |
| **AZ** (oeste EUA) | `https://openapi.tuyaus.com` | `wss://wsmsgs.iot-wus.com` |
| EU | `https://openapi.tuyaeu.com` | `wss://wsmsgs.iot-eu.com` |
| IN | `https://openapi.tuyain.com` | `wss://wsmsgs.iot-ap.com` |
| **UE** (leste EUA) | `https://openapi-ueaz.tuyaus.com` | `wss://wsmsgs.iot-eus.com` |
| WE | `https://openapi-weaz.tuyaeu.com` | `wss://wsmsgs.iot-weu.com` |
| SG | `https://openapi-sg.iotbing.com` | `wss://wsmsgs.iot-sea.com` |

### 6.2 Cabeçalhos e envelope
- REST: `Authorization: Bearer {Api-key}`. Nos POST, corpo JSON (o SDK usa `requests` com `json=`, que envia `Content-Type: application/json`).
- WebSocket: `Authorization: {Api-key}`, **sem** `Bearer`.

```json
{ "success": true, "t": 1710234567890, "result": { } }
```
```json
{ "success": false, "code": 1108, "msg": "uri path invalid" }
```

**SONDAGEM:** sem chave, `devices/all` veio com **HTTP 200** e `{"code":1010,"msg":"token invalid","success":false,...}`. Verificar `success`, não só o status HTTP. `code` pode ser número ou texto (`"DEVICE_NOT_EXIST_V2"`).

| Código | Significado documentado |
|---|---|
| 1010 | token invalid (chave vencida ou inválida) |
| 1108 | caminho incorreto |
| 1109 | entrada inválida na captura (citado como exemplo comum) |
| 10001 | parâmetro inválido |
| 10010 / 10011 | usuário não existe / sem contato vinculado |
| 40000901 / 40000903 | aparelho / modelo não existe |
| 429 | limite; esperar e respeitar `Retry-After` |
| 500 | erro do servidor |

### 6.3 Listar e ler estado
Fonte: `…/references/device-query.md`

`GET /v1.0/end-user/devices/all` (sem parâmetros, sem paginação)
```json
{
  "success": true,
  "result": {
    "devices": [
      {
        "category": "dj",
        "category_name": "Light Source",
        "device_id": "0620068884f3eb414579",
        "name": "Living Room Smart Ceiling Light",
        "online": true,
        "product_id": "bcsbx******ss4xxx"
      }
    ],
    "total": 3
  }
}
```

`GET /v1.0/end-user/devices/{device_id}/detail`
```json
{
  "success": true,
  "t": 1773473029779,
  "result": {
    "device_id": "0620068884f3eb414579",
    "name": "Living Room Smart Ceiling Light",
    "category": "dj",
    "category_name": "Light Source",
    "product_name": "WiFi Smart Light",
    "online": true,
    "firmware_version": "1.0.0",
    "firmware_update_available": false,
    "properties": {
      "bright_value": 100,
      "control_data": "1000000000000000a010a",
      "countdown": 0,
      "do_not_disturb": false,
      "switch_led": true,
      "work_mode": "colour"
    }
  }
}
```
Aparelho inexistente: `success: true` com `"result": null`.

Também existem: `GET /v1.0/end-user/homes/all`, `GET /v1.0/end-user/homes/{home_id}/rooms`, `GET /v1.0/end-user/homes/{home_id}/devices` e `GET /v1.0/end-user/homes/room/{room_id}/devices`.

### 6.4 Capacidades e controle
Fonte: `…/references/device-control.md`

`GET /v1.0/end-user/devices/{device_id}/model`: `result.model` é um **texto JSON** que precisa ser lido de novo. Depois de lido:
```json
{
  "modelId": "000004****",
  "services": [ { "code": "", "name": "", "description": "",
    "properties": [
      { "abilityId": 20, "code": "switch_led", "name": "Switch", "description": "Light switch",
        "accessMode": "rw", "typeSpec": { "type": "bool" } },
      { "abilityId": 22, "code": "bright_value", "name": "Brightness", "description": "Brightness adjustment",
        "accessMode": "rw",
        "typeSpec": { "type": "value", "min": 10, "max": 1000, "step": 1, "unit": "", "scale": 0 } }
    ] } ]
}
```
`accessMode`: `ro` leitura, `wr` escrita, `rw` ambos.

`POST /v1.0/end-user/devices/{device_id}/shadow/properties/issue`
```json
{ "properties": "{\"switch_led\": true, \"bright_value\": 500}" }
```
```json
{ "success": true, "t": 1710234567890, "result": {} }
```
- Só `bool`, `enum`, `value` e `string`. `raw`, `bitmap`, `struct` e `array` não são aceitos para comando.
- Sucesso significa comando aceito, não executado. Confirmar pelo WebSocket ou por `detail` após 1 a 2 s.
- Os códigos (`switch_led`, `switch_1`…) variam: ler do `model`.
- Pausa recomendada entre comandos em lote: 0,5 a 1 s.

### 6.5 Foto
Fonte: `…/references/ipc-cloud-capture.md`

**Passo 1:** `POST /v1.0/end-user/ipc/{device_id}/capture/allocate`
```json
{ "capture_json": "{\"device_id\":\"6c95a7a3...\",\"capture_type\":\"PIC\",\"pic_count\":1}" }
```
```json
{
  "success": true,
  "result": {
    "success": true,
    "status": "ACCEPTED",
    "device_id": "6c95a7a3...",
    "capture_type": "PIC",
    "bucket": "ty-cn-storage30",
    "image_object_key": "/path/to/1234567890_0.jpg",
    "encryption_key": "abc123...",
    "upload_async_hint": "bucket/objectKey only mean upload slots were allocated; the device may still be uploading.",
    "pic_count_requested": 1,
    "pic_count_effective": 1,
    "pic_slots": [
      { "success": true, "image_object_key": "/path/to/1234567890_0.jpg", "encryption_key": "abc123..." }
    ]
  }
}
```
`status` aqui: `ACCEPTED` ou `REJECTED`. Tratar `REJECTED` como "sem foto". Com `pic_count` maior que 1 (limite 1–5), resolver cada item de `pic_slots`.

**Passo 2:** esperar 2 s e chamar `POST /v1.0/end-user/ipc/{device_id}/capture/resolve`
```json
{ "resolve_json": "{\"device_id\":\"6c95a7a3...\",\"capture_type\":\"PIC\",\"bucket\":\"ty-cn-storage30\",\"image_object_key\":\"/path/to/1234567890_0.jpg\",\"encryption_key\":\"abc123...\",\"user_privacy_consent_accepted\":true}" }
```
Pronta:
```json
{ "success": true, "result": { "status": "ACCEPTED", "decrypt_image_url": "https://...", "message_for_user": "ok" } }
```
Ainda não:
```json
{ "success": true, "result": { "status": "NOT_READY", "error_code": "OBJECT_NOT_READY", "message_for_user": "object not uploaded yet or empty (check contentLength)" } }
```
- Repetir a cada ~2 s, até 30 s; depois, até 3 tentativas a cada 3 s.
- **Divergência oficial:** o repositório usa `ACCEPTED` quando pronta; tuya.ai/developer/docs mostra `READY`. Regra segura: enquanto `NOT_READY`, repetir; fora disso, pronta **só se** `decrypt_image_url` existir e não for vazia.
- `user_privacy_consent_accepted: true` só depois de o dono concordar. Com `false`, volta `raw_presigned_image_url`, com arquivo cifrado.
- **Não especificado:** domínio e validade da URL, se exige cabeçalho, tamanho, dimensões, tipo de JPEG, comportamento com a câmera dormindo.

### 6.6 WebSocket
Fonte: `…/references/device-message.md` e `…/scripts/tuya_device_mq_client.py`

Conectar com o cabeçalho e ouvir. O cliente oficial não envia mensagem de inscrição; o filtro por aparelho é feito no cliente.
```json
{
  "data": {
    "devId": "36040531cc50e35ee60d",
    "status": [
      { "code": "led_switch", "value": true, "time": 1773668532000 },
      { "code": "bright_value", "value": 255, "time": 1773668532000 }
    ]
  },
  "eventType": "devicePropertyChange"
}
```
```json
{
  "data": { "devId": "6c8b3a57470efd4d9cun7h", "status": "online", "time": 1773668467323 },
  "eventType": "onlineStatusChange"
}
```
- **`data.status` é lista no primeiro evento e texto no segundo.** Conferir `eventType` antes.
- Erro: mensagem com `error`, `errorMsg`, `errorCode` diferente de `SUCCESS`, ou `success: false`.
- Fechamentos fatais, sem reconectar: 1002, 1003, 1008, 1011. Nos demais, reconectar com espera crescente.
- **SONDAGEM (oeste e leste):** sem chave ou com chave inválida, o servidor aceita a conexão (HTTP 101) e envia um ping. Com chave inválida, no oeste, fechou após ~30 s com **código 1008, "Unauthorized"**. Portanto **conectar não prova que a chave vale**: validar antes com `devices/all` e responder aos pings.
- **Não especificado:** intervalo de ping, limite de conexões por chave, reenvio de eventos perdidos, tamanho máximo, valores `raw` e qualquer evento de campainha. Após reconectar, reler o estado.
- A pausa mínima de 30 minutos citada nos documentos é para **notificações** (SMS, e-mail, push), não para o som do painel.

### 6.7 Campainha: nomes para procurar no teste (não garantidos)
- `doorbell_pic` e `alarm_message`: código do Home Assistant (categoria `sp`).
- `initiative_message`, Base64 de um JSON com `cmd` = `ipc_doorbell` e `files`: projeto LSC, **via Pulsar**.
- DPs 154, 115, 185 e 212: relatos e projetos de terceiros, fora da rota I.

O firmware deve registrar todo evento desconhecido da campainha (sem gravar a chave) em vez de assumir um nome.

## 7. Limites desta verificação

- O fórum do Home Assistant e as issues do GitHub foram lidos por extrator; a cópia bruta deu 403. Citações curtas podem ter pequenas diferenças.
- `support.tuya.com` não abriu (redirecionamentos em excesso).
- Não fiz login em tuya.ai: tela da chave, validade e cota seguem desconhecidas.
- As sondagens provam que os endereços existem, não que funcionam com a sua conta ou campainha.
- Nenhum relato encontrado de alguém usando a rota I num ESP32 ou com campainha.
