# 01 — Exploração: Tuya + painel ESP32-S3 sem comprar mais nada

Pesquisa feita em 26/12/2026. Nada foi testado com conta, chave ou aparelho real: a campainha e o painel ainda não chegaram.

**Como ler**
- **FATO** = li na fonte primária (documentação oficial ou código do repositório), com número C no fim do documento.
- **FATO (fórum)** = relato de usuário, não é documentação oficial.
- **INFERÊNCIA** = raciocínio meu, precisa de teste.
- **SUPOSIÇÃO** = coisa que ninguém confirmou sobre a sua casa. A principal: *as lâmpadas e tomadas são Tuya WiFi*. Se forem Zigbee, só funcionam com hub; se forem de outra marca, as rotas abaixo não servem para elas.

## 1. Resumo

O melhor caminho é novo: em 2026 a Tuya publicou uma API para o usuário final, com **uma única chave** (`sk-...`). Com ela dá para listar e controlar aparelhos, receber mudanças em tempo real por WebSocket e **pedir uma foto da câmera, recebendo um link já descriptografado**. São pedidos HTTPS simples, que cabem num ESP32-S3.

O que ela não promete: vídeo ao vivo, nem que a *sua* campainha aceite o pedido de foto ou avise o toque por esse canal. Isso só se descobre com ela em mãos.

### Ranking

| # | Rota | Serve para | Viabilidade | Custo | Precisa do Xiaomi? |
|---|---|---|---|---|---|
| 1 | **I. API de usuário final (tuya.ai)**: rota nova, fora da lista original | Controle, estado, toque (a confirmar), foto (a confirmar) | **Alta** para controle; **média** para toque e foto | Sem preço publicado; fase de testes com limites não divulgados | Não |
| 2 | **H. O painel vira um aparelho Tuya (TuyaOpen)** | Acordar a tela por automação do app; disparar cenas | **Média** | 2 licenças grátis; a 3ª custa US$ 0,69 | Não |
| 3 | **D. Foto do evento (`movement-configs`)** | Foto do momento do toque | **Média** | Cota grátis da rota A | Não (ou sim, para simplificar) |
| 4 | **C. Fila de mensagens oficial (Pulsar)** | Toque + referência da foto | **Média**, com ajudante | Cota grátis | Na prática sim |
| 5 | **B. Controle local (LAN)** | Lâmpadas e tomadas rápidas | **Média/alta** para luzes 3.4/3.5; **baixa** para a campainha | Grátis | Não |
| 6 | **A. OpenAPI clássica direto no ESP** | Controle e estado | **Média** | Grátis, com teto baixo e renovação | Não |
| 7 | **J. Ler a notificação no Xiaomi**: rota nova | Plano B para o toque | **Média/baixa** | Grátis | Sim |
| 8 | **F. Xiaomi com ponte própria / go2rtc / Home Assistant** | Traduzir o que o ESP não fala; tentar vídeo | **Média** (ponte), **baixa** (HA) | Grátis | Sim |
| 9 | **E. Vídeo ao vivo no ESP** | Ver em movimento | **Baixa** | Cota grátis | Provavelmente sim |
| 10 | **G. Sem Tuya (433 MHz, abrir, farejar WiFi)** | Só o toque | **Baixa** / fora do escopo | 433 MHz exige peça | Não |

### Combinação recomendada

1. **Base:** rota I direto no ESP para luzes, tomadas, estado e, no futuro, ar-condicionado.
2. **Toque:** primeiro testar se o WebSocket da rota I avisa. Se não avisar, usar a rota H: automação no app "campainha tocou → liga o DP do painel".
3. **Imagem:** ao receber o toque, tocar o som e acordar a tela **na hora**, com "Buscando imagem…". Em paralelo, pedir a foto (rota I) e mostrar quando chegar. Se a campainha recusar, usar a rota D.
4. **Velocidade (opcional, depois):** rota B só para luzes que responderem pela rede local.
5. **Xiaomi:** só entra se as etapas 2 e 3 falharem no ESP. Sempre escondido, nunca como tela.
6. **Vídeo ao vivo:** não prometer. Tratar como experimento da rota E.

**Para o arquiteto:** isolar tudo atrás de três interfaces (`controle`, `evento_de_toque`, `imagem`), para trocar de rota sem refazer a tela.

### Ordem dos testes quando a campainha chegar

1. Parear no app e olhar o painel dela: toca? tira foto? qual o plano de nuvem?
2. App → Cenas → Automação → "Quando o status do dispositivo mudar" → campainha. **Anotar todas as condições oferecidas.** Decide a rota H.
3. Com a chave da rota I, num computador ou no Termux: listar aparelhos e ler o `model` da campainha.
4. Deixar o WebSocket ouvindo todas as mensagens e tocar 10 vezes. Decide a rota I para o toque.
5. Logo após tocar, pedir a foto. Repetir com ela dormindo há 10 minutos. Decide a imagem.
6. Só depois disso, gravar no ESP.

---

## 2. Rotas em detalhe

### I. API de usuário final da Tuya (tuya.ai) — recomendada

**Como funciona**
- **FATO:** a Tuya mantém o repositório `tuya/tuya-openclaw-skills`, que documenta "Tuya's 2C end-user APIs" (C1). A mesma API está documentada em tuya.ai/developer/docs (C2).
- **FATO:** autenticação por cabeçalho `Authorization: Bearer {Api-key}`, sem assinatura HMAC (C3).
- **FATO:** as duas letras depois de `sk-` indicam o data center: `AZ` = `https://openapi.tuyaus.com`; `UE` = `https://openapi-ueaz.tuyaus.com` (C4).
- **FATO:** controle: `POST /v1.0/end-user/devices/{device_id}/shadow/properties/issue`. O campo `properties` é um **texto JSON dentro do JSON**, não um objeto (C5).
- **FATO:** listar: `GET /v1.0/end-user/devices/all`. Capacidades: `GET /v1.0/end-user/devices/{device_id}/model` (C5).
- **FATO:** tempo real: WebSocket `wss://wsmsgs.iot-wus.com` (AZ) ou `wss://wsmsgs.iot-eus.com` (UE), com eventos `devicePropertyChange` e `onlineStatusChange` (C6). Aqui a chave vai no cabeçalho `Authorization` **sem** a palavra `Bearer` (C7).
- **FATO:** foto: `POST /v1.0/end-user/ipc/{device_id}/capture/allocate`, esperar, depois `POST .../capture/resolve`. Com `user_privacy_consent_accepted: true` volta `decrypt_image_url` (C8).
- **FATO:** também grava vídeo curto de 1 a 60 s (`VIDEO`) (C8). O formato do arquivo não é informado.
- **FATO:** **não** há vídeo ao vivo: "Live video streaming — Pull real-time video streams or view camera live footage" está na lista de não suportados (C9).

**O que você configura:** parear tudo no app, obter a chave em tuya.ai com a mesma conta/região e digitá-la uma vez no painel.

**No ESP32-S3**
- **FATO:** o `esp_websocket_client` da Espressif aceita cabeçalhos extras (`headers`), o que a autenticação exige (C10).
- **FATO:** o `esp_new_jpeg` decodifica 640×480 no S3 a 17,90–20,46 fps, mas só JPEG *baseline*, não progressivo (C11). **INFERÊNCIA:** uma foto VGA aparece em menos de 0,1 s depois de baixada.

**Viabilidade:** alta para controle. Média para toque e foto, porque:
- **Toque:** o canal envia mudanças de propriedades. A documentação não cita campainha. Os dados dela costumam ser do tipo `raw`/texto codificado, e não achei prova de que passem por aqui.
- **Foto:** a documentação fala em câmeras IPC, sem citar bateria. **FATO (fórum):** um usuário do tópico de campainhas escreveu uma ferramenta para uma API de captura de câmera e relatou "as far as my device does not support this API, I could neither test it nor publish it" (C12). Não confirmei se é exatamente este endpoint.

**Custo e limites**
- **FATO:** "All currently available API endpoints are in a **trial phase**", com limites e cotas (C13). Os números para aparelhos **não são publicados**.
- **FATO:** o erro 1010 indica chave expirada (C14). A validade não é informada.
- **INFERÊNCIA:** por ser fase de testes, pode mudar de regra ou passar a cobrar.

**Restrição importante**
- **FATO:** a documentação diz "The WebSocket client must run server-side only. Direct connections from browsers or mobile clients are prohibited to prevent API Key exposure." (C15).
- **INFERÊNCIA:** um painel seu, na sua casa, com a sua chave, não é navegador nem celular, mas também não é um "servidor" no sentido usual. Fica numa zona cinzenta. A alternativa estritamente conforme é o Xiaomi ouvir e repassar.

**Segurança:** a chave controla a casa inteira e pede fotos da sua porta. Quem pegar o painel e ler a memória leva a chave. Nunca colocar no código nem no GitHub; guardar em NVS, com criptografia de flash quando o firmware estiver estável (a criptografia pode ser irreversível, não ligar no início).

**Latência**
- **FATO:** a recomendação oficial para foto é esperar 2 s, repetir a cada ~2 s, com limite padrão de 30 s (C16).
- **INFERÊNCIA:** foto em 3 a 10 s se a campainha estiver acordada; comando de luz em 0,3 a 1,5 s.

**Como testar:** itens 3 a 5 da ordem de testes. Os scripts Python oficiais fazem tudo sem ESP.

**Desconhecido:** cota real; validade da chave; se o WebSocket leva o toque; se a campainha aceita `capture`; se 3 painéis podem conectar ao mesmo tempo com a mesma chave (se não, um painel recebe e avisa os outros pela rede local).

---

### H. O próprio painel como aparelho Tuya (TuyaOpen)

**Como funciona**
- **FATO:** o TuyaOpen lista "ESP32/ESP32C3/ESP32S3 | Supported" (C17), com placa genérica `boards/ESP32/ESP32-S3`.
- **FATO:** existe também o `TuyaOpen-Core`, versão em biblioteca, com porte para ESP-IDF e medição no ESP32-S3 (C18). Mais fácil de encaixar num firmware próprio com LVGL. O guia pede ESP-IDF 5.x, "v5.4 recommended" (C19).
- **FATO:** o painel é pareado por QR code no app e recebe comandos no evento `TUYA_EVENT_DP_RECEIVE_OBJ` (C19).
- **FATO:** na plataforma, você escolhe quais funções (DPs) do seu produto servem como "Trigger condition" e "Task" em cenas, e testa no app Smart Life ainda em desenvolvimento (C20).

**Desenho proposto (INFERÊNCIA)**

| DP do painel | Papel | Uso |
|---|---|---|
| `campainha` (bool) | Tarefa | Automação: "campainha tocou → `campainha` = ligado". O painel acorda, toca o som e volta para desligado |
| `cena` (enum) | Condição | Automação: "`cena` = sair → apaga tudo". O botão do painel dispara cenas |

**O ponto crítico**
- **NÃO ENCONTRADO:** nenhuma fonte oficial confirma que campainhas Tuya oferecem "alguém tocou" como condição de automação. **FATO (fórum, visto só em resumo de busca):** há relato de câmera Tuya com "Motion Detected" como condição. Movimento não é toque: dispararia com quem só passa.
- **FATO indireto:** no Home Assistant, o código das entidades de campainha diz "Neither of these reports the doorbell being rung" sobre `alarm_message` e `doorbell_pic` (C21). Ou seja, há aparelhos em que o toque só aparece embutido numa mensagem. **INFERÊNCIA:** isso reduz a chance de haver uma condição limpa no app.
- Verificar leva 1 minuto, com a campainha pareada.

**O que H não faz**
- **INFERÊNCIA:** como aparelho, o painel só enxerga os próprios DPs. Não lista outros aparelhos, não lê o estado deles e não recebe a foto. Procurei no SDK e não achei chamada para isso. Por isso H complementa a rota I, não a substitui.
- **FATO:** a parte P2P do SDK é para o aparelho **enviar** áudio e vídeo ao app (funções como `tuya_ipc_media_playback_send_video_frame`) (C22). Não achei modo de receber vídeo de outra câmera.

**O que você configura:** conta na plataforma, criar um produto, definir DPs, ativar cenas, pegar as licenças, gravar, parear, criar a automação.

**Custo**
- **FATO:** "Every developer can claim 2 free device licenses"; a de conexão IoT custa US$ 0,69 por aparelho, "one-time, no usage fees" (C23).
- **INFERÊNCIA:** para 3 painéis há 3 saídas: pagar US$ 0,69; ou só um painel ser aparelho Tuya e avisar os outros pela rede. A segunda respeita o "não comprar nada".

**Segurança:** UUID e AuthKey identificam só o painel. Se vazarem, o dano é bem menor que o da chave da rota I. É a rota mais segura.

**Latência:** **INFERÊNCIA**, 0,5 a 3 s. Medir.

**Memória**
- **FATO:** o TuyaOpen-Core mediu ~232 KB de memória dinâmica em regime no ESP32 (com WiFi e BLE); o BLE responde por ~72 KB (C18).
- **INFERÊNCIA:** somar LVGL e as conexões da rota I é apertado, mas possível, com buffers na PSRAM e sem BLE. Não ligar H e I juntas na primeira versão sem medir.

**Como testar:** antes da campainha chegar, já dá para gravar o exemplo `switch_demo`, parear e criar uma automação com horário para ligar o DP. Isso valida metade da rota.

**Desconhecido:** condição "tocou" no app; se as licenças grátis valem por tempo ilimitado (a página não cita prazo).

---

### D. Foto do evento na nuvem

**Como funciona**
- **FATO:** o código `lsc-doorbell-event-bridge` mostra que `initiative_message` (DP 212) é um JSON em Base64 com `cmd` (`ipc_doorbell` para toque) e `files` = bucket, caminho, identificador e validade (C24).
- **FATO (fórum):** `GET /v1.0/devices/{id}/movement-configs?bucket=...&file_path=...` devolve a URL do arquivo. O arquivo tem versão (4 bytes), IV (16), 44 bytes a pular e o resto em AES-CBC; a chave é o texto após o `.jpeg` na mensagem (C25).
- **FATO (fórum):** é preciso habilitar uma "Beta API" no projeto: "I needed to authorize the Beta API" (C25).
- **FATO (fórum):** varia por modelo: uns recebem DP 154, outros 115 ou 185, e houve meses em que as mensagens pararam (C25).
- Não encontrei documentação oficial desse formato.

**Vantagem:** é a foto do instante do toque. A da rota I é tirada depois, e a pessoa pode já ter saído.

**No ESP:** **INFERÊNCIA**, viável. AES-CBC é acelerado por hardware no S3, e uma foto VGA tem dezenas de KB. A dificuldade é receber a mensagem (rota C), não a foto.

**Plano de nuvem pago:** **DESCONHECIDO.** A loja diz que a foto do visitante é salva na nuvem (C26), mas não diz se é grátis. Nos relatos do fórum, ninguém menciona exigir plano.

**Validade da foto:** os relatos divergem: "one minute" e "a couple of hours" (C25). Baixar imediatamente.

**Viabilidade:** média. **Custo:** cota da rota A. **Segurança:** igual à rota A.
**Latência (INFERÊNCIA):** 2 a 6 s após o toque.
**Teste:** ver no console da Tuya quais mensagens chegam ao tocar e rodar a descriptografia num computador.

---

### C. Como o aviso do toque chega

| Caminho | Situação | Serve no ESP? |
|---|---|---|
| WebSocket da rota I | FATO: existe. Toque: desconhecido | **Sim** |
| Automação → DP do painel (rota H) | FATO: mecanismo existe. Condição "tocou": desconhecida | **Sim** |
| Fila oficial (Pulsar) | FATO: há projeto que recebe o toque assim, voltado a campainhas a bateria (C24) | Não achei cliente para ESP32 |
| MQTT do compartilhamento (o do Home Assistant) | FATO: MQTT com credenciais temporárias obtidas por API (C27) | Possível, trabalhoso |
| Perguntar à nuvem sem parar | Cota não permite (rota A) | **Não** |

- **FATO:** a fila é uma versão modificada do Pulsar ("customized and modified based on open source Pulsar") (C28), com mensagens cifradas em AES. O Python oficial usa `pulsar+ssl://mqe.tuyaus.com:7285/`. Só listo endereços vistos em código; não achei endereço de data center leste dos EUA nesses exemplos.
- **INFERÊNCIA:** escrever um cliente Pulsar para ESP32 não compensa. Se for esta rota, usar o Xiaomi como ponte.
- **INFERÊNCIA:** o MQTT de compartilhamento depende de um cliente registrado pela Tuya para o Home Assistant; reutilizá-lo num firmware próprio é incerto.

**Viabilidade:** média com ajudante. **Custo:** até 68 mil mensagens/mês grátis (C29). **Latência (INFERÊNCIA):** 1 a 3 s. **Segurança:** o Access Secret ficaria no Xiaomi, não no ESP.

---

### A. OpenAPI clássica (projeto na plataforma Tuya)

- **FATO:** cada pedido leva assinatura HMAC-SHA256 sobre `client_id + access_token + t + nonce + stringToSign` (C30). O ESP32 faz isso com mbedTLS, mas precisa de hora certa (NTP) e renovação de token.
- **FATO (limites do teste grátis):** 26 mil chamadas/mês, 68 mil mensagens/mês, 50 aparelhos, **só 10 controláveis**, 1 data center, uso comercial proibido (C29). Ao estourar, "the service will be suspended until the allowance is refreshed next month" (C29).
- **Conta:** 30 dias ÷ 26.000 = 1 chamada a cada ~100 s, somando **todos** os painéis. Consultar a nuvem para detectar o toque está descartado.
- **Validade:** divergente. O suporte da Tuya fala em até 6 meses com pedido de extensão (vi só em resumo de busca, a página não abriu); a página do produto mostra "1 Month(s)". Conferir no console.
- **Data center do Brasil: ponto de atenção.** Uma página lista Brasil em Western America (C31). Outra registra, em 25/11/2025, a mudança do Brasil para **Eastern America**, valendo para apps novos: "Existing apps remain unaffected" (C32). **INFERÊNCIA:** a conta Smart Life continua no oeste. Não fixar no código; deixar configurável. Na rota I o prefixo da chave resolve.

**Viabilidade:** média; a rota I faz o mesmo com menos trabalho. **Latência (INFERÊNCIA):** 0,3 a 1,5 s.
**Segurança:** pior que a rota I: o Access Secret abre o projeto inteiro.
**Teste:** API Explorer no site da Tuya, antes de programar.
**Desconhecido:** renovação real do teste grátis e efeito do limite de 10 com a sua quantidade de aparelhos.

---

### B. Controle local pela rede de casa

- **FATO:** existe biblioteca Arduino para ESP32: `F1chter/LynkTuyaLocal`, protocolos **3.4 e 3.5**, sem 3.3, com `setDps()` para liga/desliga, número e texto (C33). É pequena e recente; tratar como ponto de partida.
- Para 3.3 **não encontrei** biblioteca pronta para ESP32. O TinyTuya (Python) cobre 3.1 a 3.5 e serve de referência.
- **FATO:** cada aparelho exige a `local_key`, e "If you ever reset or re-pair your smart devices, the Local_Key will be reset" (C34). Obtê-la exige um projeto da rota A ao menos uma vez.
- **FATO:** "Tuya devices only allow one TCP connection at a time" (C35). **INFERÊNCIA:** com 3 painéis, só um pode manter a conexão, ou cada um conecta, manda e desconecta.
- **FATO:** aparelhos a bateria "are asleep most of the time and do not maintain a local network connection" (C36). Logo, **não serve para a campainha**.

**Viabilidade:** média/alta para luzes e tomadas WiFi; baixa para a campainha. **Custo:** zero.
**Latência (INFERÊNCIA):** 50 a 300 ms, a mais rápida, e funciona sem internet.
**Segurança:** cada chave abre só um aparelho.
**Teste:** `tinytuya scan` mostra IP e versão do protocolo.
**Desconhecido:** versão dos seus aparelhos; se são WiFi.

---

### E. Vídeo ao vivo no ESP

- **FATO:** a Tuya oferece WebRTC para câmeras via projeto na plataforma, com sinalização por MQTT (C37). O serviço "IoT Video Live Stream" precisa ser ativado (C38).
- **FATO:** o S3 decodifica H.264 por software a 640×480 em **9 a 11 fps**, usando 2,5 MB, só *constrained baseline* (C39). Sem contar rede, criptografia e tela.
- **FATO:** a Espressif tem `esp_peer` (WebRTC) no `esp-webrtc-solution`.
- **Alerta MJPEG:** a loja declara vídeo "MJEPG" [sic], VGA a 20 fps (C26). **FATO:** o SDK da Tuya prevê esse formato (`TUYA_CODEC_VIDEO_MJPEG`) (C40), mas o go2rtc só reconhece H.264 (2) e H.265 (4) (C41).
- **INFERÊNCIA:** se for mesmo MJPEG, WebRTC/HLS da nuvem e go2rtc podem não funcionar, porque os navegadores esperam H.264. Seria irônico: MJPEG é o formato mais fácil para o ESP *mostrar*, mas o canal que o transporta (P2P do app) é fechado.
- **FATO:** outro projeto relata que "Some battery-powered camera models return black frames from the Tuya cloud HLS source while the vendor app shows a picture through a peer-to-peer channel" (C42).
- **FATO:** o go2rtc sabe acordar câmeras de baixo consumo publicando em `m/w/{deviceId}` (C43).

**Viabilidade:** baixa. **Custo:** cota do serviço de vídeo; consumo de bateria alto. **Latência (INFERÊNCIA):** 3 a 10 s para abrir.
**Segurança:** igual à rota A.
**Teste:** com a campainha acordada, go2rtc num computador. Se não sair imagem ali, não sairá no ESP.
**Alternativa:** série de 3 a 5 fotos (`pic_count` até 5, rota I) exibidas em sequência.
**Desconhecido:** codec real e se a nuvem converte.

---

### F. Xiaomi como ajudante escondido

| Opção | Avaliação |
|---|---|
| **Ponte própria (Python/Node no Termux)** | **Média. Preferida se precisar de ajudante.** Ouve a Tuya, baixa e decifra a foto, reduz para 480×320 e avisa o ESP por HTTP/WebSocket local |
| go2rtc | Média/baixa. Só para testar vídeo. **FATO:** pela Smart API, "Smart Life accounts are NOT supported" (C38) |
| Home Assistant Core no Termux | **Baixa.** Pesado e sem suporte |

- **FATO:** o suporte oficial à instalação Core acabou: "support will end in six months (with release 2025.12)" e "issue reports will no longer be accepted" (C44). Continua possível, por conta própria. A versão em desenvolvimento exige Python ≥ 3.14.2 (C45).
- **FATO:** o Home Assistant obtém a foto da câmera Tuya extraindo um quadro do **vídeo** (C46). Se o vídeo falhar, a foto falha também.
- **FATO:** o firmware TouchDeck faz popup de campainha, mas depende do Home Assistant.

**Problemas conhecidos (INFERÊNCIA):** a MIUI costuma encerrar apps em segundo plano (exige bateria "sem restrições", wake-lock e início automático); bateria sempre no carregador pode estufar; IP precisa ser fixo.
**Segurança:** é a melhor casa para os segredos, desde que a ponte só atenda a rede local e exija senha do ESP.
**Latência (INFERÊNCIA):** soma menos de 0,2 s.
**Custo:** zero. **Teste:** deixar um script contando por 48 h e ver se sobrevive.
**Desconhecido:** estado do aparelho e versão do Android/MIUI.

---

### J. Ler a notificação do app no Xiaomi (plano B do toque)

- **FATO:** o Termux:API lista notificações de outros apps, com `packageName` e título (C47). Exige conceder acesso a notificações.
- **INFERÊNCIA:** se o app Smart Life notifica ao tocar, um script percebe e avisa o ESP. Não usa cota nem chave da Tuya.
- Riscos: precisa consultar a cada 1 s ou menos; chamadas em tela cheia podem não virar notificação comum; o texto pode confundir toque com movimento.

**Viabilidade:** média/baixa. **Custo:** zero. **Latência (INFERÊNCIA):** 1 a 4 s.
**Segurança:** o script passa a ver **todas** as notificações: usar o Xiaomi sem contas pessoais.
**Teste:** `termux-notification-list` logo após tocar.
**Desconhecido:** o que o app realmente publica.

---

### G. Alternativas sem Tuya

- **433 MHz EV1527:** a loja cita essa codificação para o sino (C26). O ESP32-S3 só tem WiFi e Bluetooth; receber 433 MHz **exige um receptor que você não tem**. Fora do escopo. Fica como melhor reserva barata no futuro: toque instantâneo e sem internet.
- **Abrir a campainha** e ligar o botão a algo: exige outra placa do lado de fora, perde a garantia e a vedação. Não recomendado.
- **Farejar o WiFi (ARP/DHCP):** a campainha dorme e, ao acordar, volta à rede; o ESP poderia notar. **FATO (fórum):** um usuário detecta o despertar por ping em "no more than 1 second" (C48).
  - **INFERÊNCIA:** não distingue toque de movimento, de checagem periódica ou de você abrindo o app. Além disso, algumas mantêm o WiFi ligado em baixo consumo e nunca "somem".
  - Uso possível: adiantar a conexão, nunca tocar o som.

**Viabilidade:** baixa. **Custo:** zero, exceto 433 MHz. **Segurança:** sem segredos.
**Teste:** ping contínuo, tocar 10 vezes, depois só passar na frente 10 vezes, e comparar.

---

## 3. Riscos que valem para tudo

1. **Bateria:** cada foto ou vídeo pedido acorda a campainha. Pedir só no toque, uma vez, por **um** painel, que repassa aos outros.
2. **Dependência da nuvem:** sem internet, só a rota B funciona.
3. **Três painéis:** eleger um principal que fala com a Tuya e avisa os demais pela rede local. Economiza cota, memória e bateria.
4. **Anúncio impreciso:** a loja revendedora fala em 1000 mAh e a imagem do anúncio em 400 mAh. Não confiar no codec até medir.
5. **Privacidade:** as fotos da porta passam pela nuvem da Tuya em qualquer rota viável de imagem.
6. **Ar-condicionado:** se for por infravermelho, exigirá um controle IR Tuya (compra futura). Só AC com WiFi Tuya entra direto.

## 4. O que não consegui verificar

- Issues do Home Assistant 183921, 194025 e 60837: o acesso ao GitHub Issues foi negado (403). Não me apoiei nelas.
- Artigos de `support.tuya.com`: erro de redirecionamento. O que cito de lá está marcado como resumo de busca.
- O tópico do fórum do Home Assistant foi lido por ferramenta de extração, não pelo texto bruto; vale reconferir as citações.
- Cota e validade da chave da rota I: não publicadas.
- Condição "alguém tocou" nas automações do app: nenhuma fonte.
- Nenhum relato de alguém usando a rota I num ESP32.

## 5. Afirmações para o verificador

Commits lidos: `tuya-openclaw-skills` 5be0835, `TuyaOpen` 606fd12, `TuyaOpen-Core` d67fa73, `go2rtc` d9f8b7a, `LynkTuyaLocal` 43d18da, `lsc-doorbell-event-bridge` 0847e09.

1. **C1** — Repositório oficial da Tuya "built on Tuya's 2C end-user APIs". https://github.com/tuya/tuya-openclaw-skills (`README.md`)
2. **C2** — Mesma API documentada no site, "Trial Phase · Rate Limits Apply". https://tuya.ai/developer/docs
3. **C3** — "Via Header `Authorization: Bearer {Api-key}`". https://github.com/tuya/tuya-openclaw-skills/blob/master/tuya-smart-control/SKILL.md
4. **C4** — Prefixos AZ e UE e seus endereços. https://github.com/tuya/tuya-openclaw-skills/blob/master/tuya-smart-control/references/api-conventions.md
5. **C5** — Endpoints de controle, `model` e listagem; `properties` é string. https://github.com/tuya/tuya-openclaw-skills/blob/master/tuya-smart-control/references/device-control.md
6. **C6** — Endereços WebSocket e os dois tipos de evento. https://github.com/tuya/tuya-openclaw-skills/blob/master/tuya-smart-control/references/device-message.md
7. **C7** — WebSocket sem `Bearer`: `headers = {"Authorization": self._api_key}`. https://github.com/tuya/tuya-openclaw-skills/blob/master/tuya-smart-control/scripts/tuya_device_mq_client.py
8. **C8** — `capture/allocate`, `capture/resolve`, `decrypt_image_url`, `PIC`/`VIDEO`, limites 1–5 e 1–60. https://github.com/tuya/tuya-openclaw-skills/blob/master/tuya-smart-control/references/ipc-cloud-capture.md
9. **C9** — Vídeo ao vivo não suportado. https://github.com/tuya/tuya-openclaw-skills/blob/master/tuya-smart-control/SKILL.md
10. **C10** — `headers` em `esp_websocket_client`. https://github.com/espressif/esp-protocols/blob/master/components/esp_websocket_client/include/esp_websocket_client.h
11. **C11** — JPEG 640×480 no S3: 17,90 (4:2:2) e 20,46 fps (4:2:0); "only support decoding baseline JPEG". https://components.espressif.com/components/espressif/esp_new_jpeg/versions/1.0.2/readme?language=en
12. **C12** — Relato de aparelho sem suporte à API de captura (post 32). https://community.home-assistant.io/t/make-the-picture-taken-from-tuya-smart-video-doorbell-available-in-ha/362848/32
13. **C13** — "All currently available API endpoints are in a trial phase". https://github.com/tuya/tuya-openclaw-skills (`README.md`)
14. **C14** — Erro 1010, "API key has expired". https://github.com/tuya/tuya-openclaw-skills/blob/master/tuya-smart-control/references/error-handling.md
15. **C15** — "The WebSocket client must run server-side only…". https://tuya.ai/developer/docs
16. **C16** — Espera de 2 s, repetição a cada ~2 s, 30 s no total. Mesmo arquivo de C8, seção 5.
17. **C17** — ESP32-S3 "Supported" no TuyaOpen. https://github.com/tuya/TuyaOpen (`README.md`)
18. **C18** — Porte ESP-IDF e memória (~232 KB em regime, BLE ≈72 KB). https://github.com/tuya/TuyaOpen-Core (`README.md`)
19. **C19** — Guia ESP-IDF: v5.4, QR code, `TUYA_EVENT_DP_RECEIVE_OBJ`. https://tuyaopen.ai/docs/tuyaopen-core/esp-idf-quick-start
20. **C20** — DPs como condição e tarefa de cena, teste no Smart Life. https://developer.tuya.com/en/docs/iot/scenario?id=K93ixsq31ruhg
21. **C21** — "Neither of these reports the doorbell being rung". https://github.com/home-assistant/core/blob/dev/homeassistant/components/tuya/event.py
22. **C22** — P2P com funções de envio. https://github.com/tuya/TuyaOpen-Core (`p2p-core/svc_streaming_p2p/include/tuya_ipc_media_stream.h`)
23. **C23** — "Every developer can claim 2 free device licenses"; US$ 0,69 "one-time, no usage fees". https://tuyaopen.ai/pricing
24. **C24** — `initiative_message`/212 em Base64, `ipc_doorbell`, `files`; foco em bateria. https://github.com/GiannBart/lsc-doorbell-event-bridge (`lsc_doorbell_bridge/tuya_message.py`, `app.py`, `README.md`)
25. **C25** — `movement-configs`, cabeçalho 4+16+44, AES-CBC, Beta API, variação de DPs, validade da foto (posts 1–32, com destaque para 21, 23, 24, 25, 27, 30 e 32). https://community.home-assistant.io/t/make-the-picture-taken-from-tuya-smart-video-doorbell-available-in-ha/362848?page=2
26. **C26** — Ficha da revendedora: VGA, "MJEPG", 20 fps, EV1527, 1000 mAh, foto salva na nuvem. Página voltampgear.shop, SKU 3256805305999622 (li a cópia salva pelo coordenador; URL exata não registrada).
27. **C27** — MQTT com credenciais de `/v1.0/m/life/ha/access/config`. https://github.com/tuya/tuya-device-sharing-sdk (`tuya_sharing/mq.py`)
28. **C28** — Fila baseada em Pulsar modificado. https://developer.tuya.com/en/docs/iot/integrate-mq?id=Kavqdgattt1y2 ; endereço em https://github.com/tuya/tuya-pulsar-sdk-python
29. **C29** — Teste grátis: 26 mil chamadas, 68 mil mensagens, 50 aparelhos, 10 controláveis, suspensão ao estourar. https://developer.tuya.com/en/docs/iot/membership-service?id=K9m8k45jwvg9j
30. **C30** — Assinatura HMAC-SHA256. https://developer.tuya.com/en/docs/iot/new-singnature?id=Kbw0q34cs2e5g
31. **C31** — Brasil → Western America, `openapi.tuyaus.com`. https://github.com/tuya/tuya-home-assistant/blob/main/docs/regions_dataCenters.md
32. **C32** — 25/11/2025: Brasil Western → Eastern para apps novos. https://developer.tuya.com/en/docs/iot/oem-app-data-center-distributed?id=Kafi0ku9l07qb
33. **C33** — "Supported v3.4 and v3.5 devices"; `setDps`. https://github.com/F1chter/LynkTuyaLocal
34. **C34** — `Local_Key` muda ao re-parear. https://github.com/jasonacox/tinytuya (`README.md`)
35. **C35** — "Tuya devices only allow one TCP connection at a time". Mesmo README.
36. **C36** — Aparelhos a bateria dormem e não mantêm conexão local (o texto exemplifica com sensores). Mesmo README.
37. **C37** — WebRTC oficial com MQTT. https://developer.tuya.com/en/docs/iot/webrtc?id=Kacsd4x2hl0se
38. **C38** — "Smart Life accounts are NOT supported" (Smart API) e necessidade do `IoT Video Live Stream` (Cloud API). https://github.com/AlexxIT/go2rtc/blob/master/internal/tuya/README.md
39. **C39** — H.264 por software no S3: 640×480 a 9 fps (uma tarefa) e 11 (duas), 2,5 MB. https://components.espressif.com/components/espressif/esp_h264/versions/1.4.1/readme?language=en
40. **C40** — `TUYA_CODEC_VIDEO_MJPEG`. https://github.com/tuya/TuyaOpen-Core (`p2p-core/svc_streaming_p2p/include/tuya_ipc_media.h`)
41. **C41** — `codecType` "2 = H264, 4 = H265 (HEVC)". https://github.com/AlexxIT/go2rtc/blob/master/pkg/tuya/interface.go
42. **C42** — Quadros pretos no HLS de algumas câmeras a bateria. https://github.com/Ebenhoeh80/tuya_project_cloud (`README.md`)
43. **C43** — Mensagem de despertar `m/w/%s`. https://github.com/AlexxIT/go2rtc/blob/master/pkg/tuya/mqtt.go
44. **C44** — Fim do suporte ao Core com a 2025.12. https://home-assistant.io/blog/2025/05/22/deprecating-core-and-supervised-installation-methods-and-32-bit-systems/
45. **C45** — `requires-python = ">=3.14.2"` (ramo dev). https://github.com/home-assistant/core/blob/dev/pyproject.toml
46. **C46** — Foto extraída do vídeo com ffmpeg. https://github.com/home-assistant/core/blob/dev/homeassistant/components/tuya/camera.py
47. **C47** — Termux:API devolve `packageName` e título das notificações. https://github.com/termux/termux-api/blob/master/app/src/main/java/com/termux/api/apis/NotificationListAPI.java
48. **C48** — Detecção por ping em "no more than 1 second". https://community.home-assistant.io/t/make-the-picture-taken-from-tuya-smart-video-doorbell-available-in-ha/362848
