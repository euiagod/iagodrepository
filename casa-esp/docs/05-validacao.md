# 05. Validação do código

26/12/2026. Revisão independente do que está em `firmware/` e `simulador/`, contra os docs 02 e 03.
Nenhuma chamada real à Tuya foi feita. Nada foi gravado em placa: **não há placa ainda**.

## 1. Veredito

**O código serve para a primeira gravação de bancada, com condições (seção 8). Ainda não serve para pendurar na parede.**

Os testes do autor passavam (83 e 15), mas não viam 12 defeitos reais. Cinco eram graves: três faziam o painel martelar a Tuya, um podia travá‑lo de vez e um impedia o segundo painel de funcionar em casas cheias. Os 12 foram corrigidos, mais um aviso que faltava no README. Uma segunda passada, depois da tela nova (doc 06), fechou mais 7: o cofre pequeno (M7), cinco baixos e um achado novo (M8). Também reduziu o aperto de memória (M6), que só a placa pode encerrar.

| Gravidade | Achados | Corrigidos | Abertos |
|---|---|---|---|
| Alta | 5 | 5 | 0 |
| Média | 8 | 7 | 1 |
| Baixa | 11 | 8 | 3 |

**Como ler a coluna "Prova".** *Teste*: há um teste que falhou antes e passa agora. *Só compilado*: o defeito foi achado lendo, o conserto compila, mas nada o executou. Só a placa prova.

## 2. Números finais

`./verificar.sh --cifrado`: **tudo passou**. As duas versões do firmware foram recompiladas do zero nesta passada; depois só mudaram dois textos da tela, e o comando completo foi repetido.

| | Início | Primeira passada | Agora |
|---|---|---|---|
| Testes do núcleo (com detector de erros de memória) | 83 de 83 | 99 de 99 | **105 de 105** (22 358 conferências) |
| Testes pela tela, no simulador | 15 de 15 | 15 de 15 | **30 de 30** (15 novos são do doc 06) |
| `painel` | RAM 45 408 B, flash 1 860 567 B | RAM 45 448 B, flash 1 862 671 B | RAM 45 684 B, flash 1 926 467 B de 4 194 304 |
| `painel_cifrado` | RAM 46 024 B, flash 1 869 855 B | RAM 46 064 B, flash 1 872 115 B | RAM 46 300 B, flash 1 935 651 B |

Nenhum teste foi apagado ou afrouxado. Os 21 novos (V1 a V21) estão em `firmware/teste/t_validacao.cpp`.

## 3. Corrigidos

### Alta

| # | Onde | O que acontecia | Prova |
|---|---|---|---|
| A1 | `nucleo/conexao.cpp:121` | A lista de aparelhos respondia erro 500 e o painel repetia a cada ~2 s, para sempre, sem contar no limite diário. Medido: **1602 pedidos por hora**. Agora espera cada vez mais, até 5 min: 19 na primeira hora | Teste V1 |
| A2 | `nucleo/conexao.cpp:84` | A Tuya pedia calma (429) com `Retry-After: 0` ou `1` e o painel obedecia ao pé da letra: **4820 pedidos por hora**. Agora há piso de 10 s, que dobra a cada 429 seguido, até 1 h: 9 na primeira hora. Um valor absurdo (68 anos) também desligava o painel para sempre; o teto agora é 24 h | Teste V2 |
| A3 | `nucleo/conexao.cpp:153`, `nucleo.cpp:181` | Avisos ao vivo que abrem, mandam uma mensagem e caem zeravam a espera: **57 680 conexões e 30 354 pedidos em 24 h**, apesar do limite de 500. Agora só uma conexão que durou 40 s zera a espera, e as listas de conferência contam no limite: 1430 conexões e 485 pedidos | Teste V3 |
| A4 | `src/main.cpp:95`, `src/wifi.cpp:34‑82` | A tarefa principal podia esperar por lugar numa fila que só ela esvazia. O Wi‑Fi também esperava segurando uma trava de que ela precisava. Resultado: painel congelado até tirar da tomada | Só compilado |
| A5 | `nucleo/nucleo_lan.cpp:51` | O retrato da casa ia num quadro só. Com 30 aparelhos de 20 propriedades ele passa de 64 KB, o transporte derruba a ligação, e o segundo painel fica **vazio, reconectando sem parar**. A rede falsa não tinha limite e escondia isso; agora tem. O retrato vai em partes de 24 KB | Teste V5 |

### Média

| # | Onde | O que acontecia | Prova |
|---|---|---|---|
| M1 | `nucleo/nucleo.cpp:156` | Ao trocar a chave, a resposta atrasada da chave **antiga** aprovava a nova: o portal dizia "Tudo certo" para uma chave recusada | Teste V4 |
| M2 | `nucleo/regra_toque.cpp:12` | O mesmo aviso de toque entregue de novo entre 10 e 60 s depois tocava a campainha outra vez | Teste V6 |
| M3 | `src/porta_http.cpp:89` | Um comando preso na fila podia sair depois de a tela já ter dito "Não deu certo": a luz acendia sozinha. Agora o pedido vence | Só compilado |
| M4 | `src/portal.cpp:30` | O portal só conferia o endereço de destino. Alguém no Wi‑Fi da casa podia alcançá‑lo pela outra interface. Agora confere também quem chama | Só compilado |
| M5 | `src/porta_lan.cpp:176` | O servidor entre painéis podia ser destruído no meio de um envio (uso de memória já liberada) | Só compilado |
| M7 | `particoes.csv`, `nucleo/nucleo_guardar.cpp`, `nucleo_intencao.cpp` | O cofre de 64 KB não comportava 30 aparelhos ricos, e cheio ele recusava a chave ou o Wi‑Fi **sem aviso**. Detalhes abaixo | Tamanho calculado; aviso e retorno: testes V17 a V20 |
| M8 | `nucleo/nucleo_intencao.cpp` | Um segundo painel que tentasse uma chave ruim e desistisse perdia o pareamento. Agora volta a ser o que era | Teste V21 (escrito junto; confirmado que falha sem o conserto) |

**M7, como ficou:**

- **Tamanho.** A partição `nvs` passou de 64 para **256 KB** nas duas versões e foi para depois dos programas (`0x820000`). Os dois espaços de programa continuam em `0x20000` e `0x420000`, com 4 MB cada; `dados`, ainda sem uso, encolheu. A tabela passou no conferidor da ESP‑IDF. Com o gerador oficial de NVS, 30 aparelhos de 20 propriedades **não cabem** em 64 KB, contando a folga para regravar. Em 256 KB coube até 60 aparelhos de 40 propriedades. O doc 03, 7.3, ainda diz 64 KB.
- **Chave e Wi‑Fi.** Antes de gravar, o painel guarda uma cópia do que funciona. Se algo não couber, tudo volta e a tela diz: "Não consegui guardar os dados novos, e nada mudou. Tente de novo."
- **O resto** (cômodos, campainha, ajustes, pareamento). O cofre mantém o valor anterior, a mudança vale enquanto o painel estiver ligado, e ele tenta de novo a cada 60 s. A tela inicial diz: "Não consegui guardar uma mudança. Ela some se o painel desligar."
- **Modelos de aparelho** que não couberem não geram aviso na casa: são só uma cópia para poupar pedidos. O registro anota.
- **Efeito colateral.** Durante o teste do portal há uma segunda cópia da chave no cofre, com a mesma proteção da primeira. Ela é apagada quando dá certo ou ao desistir. Em `painel`, como qualquer valor apagado, pode continuar legível na flash.

### Baixa

| # | Onde | O que acontecia | Prova |
|---|---|---|---|
| B1 | `src/porta_http.cpp:105` | Se a Tuya responder `Connection: close`, a conexão morta era reaproveitada e o comando seguinte falhava | Só compilado |
| B2 | `nucleo/nucleo.cpp:229` | O modelo de aparelho removido da conta ficava no cofre para sempre, ocupando os 64 KB | Teste V7 |
| B3 | `README.md`, `platformio.ini` | Quem passasse de `painel` para `painel_cifrado` deixaria a chave antiga legível na flash. O texto agora manda apagar a placa e usar chave nova | Texto |
| B4 | `src/porta_lan.cpp` | O servidor entre painéis descartava mensagens partidas. Agora junta os pedaços, até 64 KB | Só compilado |
| B7 | `nucleo/nucleo_guardar.cpp` | Faltar luz durante o teste do portal deixava gravada uma configuração não testada. Agora, ao ligar, volta a anterior | Teste V20 |
| B8 | `sdkconfig.defaults`, `src/main.cpp` | Um travamento exigia tirar da tomada. Agora a tarefa principal é vigiada, e 60 s parada reinicia o painel | Só compilado |
| B9 | `src/porta_ws.cpp` | A fila de ordens cheia perdia justamente a última. Agora só a última vale, e ela nunca se perde | Só compilado |
| B11 | `src/tela_axs15231b.cpp` | A experiência `kPararNaUltimaLinha` podia reusar uma faixa ainda em envio. Continua desligada | Só compilado |

## 4. Abertos

| # | Gravidade | Onde | Problema | Sugestão |
|---|---|---|---|---|
| M6 | Média | `sdkconfig.defaults`, pilhas | Memória interna livre: a estimativa subiu de ~27 para **~50 KB** (seção 6), acima da regra de 40 KB do doc 03, 7.3. Com o portal aberto fica perto de 39. É conta, não medida | Medir (H4). Se faltar: cache de dados de 32 KB, faixas de tela menores, uma tarefa HTTP só |
| B5 | Baixa | `nucleo_intencao.cpp` (`abrir_portal`) | Senha do portal com 10 algarismos (~33 bits). Quem gravar o rádio durante a configuração pode quebrá‑la depois e ler a chave, porque a página é HTTP | Letras e números; a tela precisa de espaço |
| B6 | Baixa | `src/portal.cpp:16` | Casa com rede 192.168.4.x (alguns roteadores mesh) conflita com o portal e anula o M4 | Trocar a faixa do portal; o endereço também aparece na tela |
| B10 | Baixa | `nucleo/paineis.cpp:196` | Alguém **dentro** da rede da casa pode atrapalhar o pareamento ou atrasar a ligação entre painéis. Não lê nem comanda nada | Aceitável em casa |

## 5. Conferências sem defeito

**API da Tuya contra o doc 02, seção 6.** Os 6 caminhos, os 7 prefixos de chave com seus endereços, `Bearer` só no REST, corpos como JSON dentro de texto, `ACCEPTED` e `READY`, os 4 códigos de fechamento e os erros 1010, 1108, 1109, 429 e 500 conferem. **Nada inventado.** Suposições que o código faz:

- **Formato de cor.** Já declarado no README. Se não reconhece, não oferece.
- **Campo `range` das opções.** O doc 02 não o copiou. Conferi no [repositório oficial](https://github.com/tuya/tuya-openclaw-skills/blob/master/tuya-smart-control/references/device-control.md): existe.
- **HTTP 401 sem JSON = chave ruim.** Dedução razoável, com segunda conferência antes de condenar.
- **Nomes como `switch_led` e `temp_current`** são reconhecidos por costume. Um nome fora do comum aparece com o nome que veio do aparelho.
- **Ping de 10 s** nos avisos ao vivo: escolha nossa; o cliente oficial usa o padrão da biblioteca dele.

**Segurança.** TLS sempre conferido, sem opção de desligar. A chave não segue redirecionamento nem vai ao domínio da foto. Não aparece no registro, na tela nem aberta na rede local. Entre painéis: AES‑256‑GCM, chave por sessão, repetição e alteração recusadas. Despejo de memória em falha está desligado. **O que não está protegido:** em `painel` a chave fica legível para quem ligar a placa no USB.

**Versão cifrada.** Só `painel_cifrado` liga a cifra (comparei os dois `sdkconfig` gerados: é a única diferença). No primeiro boot ela grava **para sempre** um bloco de eFuse (a chave HMAC, KEY0). Não liga *secure boot* nem cifra da flash, e a placa continua regravável. A versão padrão é `painel`, e o aviso está no README e no `platformio.ini`. Se KEY0 já estiver usado para outra coisa, a placa reinicia em laço, sem dano.

**Entrada hostil.** 1800 roteiros sorteados, com 60 ações cada, sob detector de erros de memória: mensagens cortadas ou adulteradas, cofre corrompido, modelos quebrados, quedas e reinícios. **Nenhuma falha.** O teste usa o decodificador JPEG do simulador, não o da placa. Também não quebra mensagens *depois* de decifradas.

**Tela.** Não achei uso de memória liberada nem trabalho de rede na tarefa da tela. Em `components/ui` só acrescentei os dois textos do M7.

**Memória da LVGL na PSRAM (`src/memoria_lvgl.cpp`, doc 06).** Está correta; não precisei mudar nada.

- *Tarefas:* o alocador da ESP‑IDF aceita chamadas de várias, e só a `app` usa a LVGL.
- *Ciclo de vida:* pedir, crescer e soltar usam a mesma família de funções. Tamanho zero e ponteiro nulo são tratados pela LVGL antes de chegar ali.
- *DMA:* as duas faixas que vão para a tela são pedidas à parte, na memória interna. Nada da LVGL vai direto para o DMA.
- *PSRAM cheia:* cai na memória interna. *PSRAM ausente:* o chip para ao ligar, antes desse código, e reinicia em laço.
- *Custo:* objetos pequenos ficam mais lentos de ler. O efeito na fluidez só a placa mostra.

**Cor de destaque (`PainelCfg.destaque`).** É limitada aos dois valores válidos ao ler do cofre, é gravada, vai para a tela e tem teste. Sem defeito.

## 6. Memória

**Medido na compilação** (`esp-idf-size`, versão `painel`): 135,1 KB de memória interna fixa, sobrando **206,7 KB** para tudo que é pedido depois. A linha "13,9 %" do PlatformIO conta só dados; não mostra a memória ocupada por código.

**O que mudou nesta passada:**

- Três pilhas da rede entre painéis (14 KB) foram para a PSRAM. Só essas, porque nunca leem nem gravam a flash.
- O Wi‑Fi usa 10 buffers fixos em vez de 16 (−9,6 KB). O painel troca poucos dados.
- O índice do cofre fica na PSRAM, para a partição maior não custar memória interna.
- Os objetos da LVGL já tinham ido para a PSRAM. A estimativa antiga **não os contava** (45 a 63 KB no simulador, parte deles na interna); era otimista.

**Estimado, não medido:**

| Item | Antes, KB | Agora, KB |
|---|---|---|
| Sobra na compilação, mais ~21 KB que o chip devolve após ligar | +228 | +228 |
| Nossas pilhas na interna | −71 | −57 |
| Pilhas do sistema (Wi‑Fi, rede, temporizadores) | −23 | −23 |
| Faixas da tela | −51 | −51 |
| Wi‑Fi | −50 | −40 |
| Som | −6 | −6 |
| **Livre, antes das partes pequenas de TLS** | **~27** | **~50** |

O portal aberto tira mais 11 KB.

Com avisos, comando e foto ao mesmo tempo, a memória externa sobra (quadro 300 KB, foto recebida até 512 KB, até 6 fotos abertas de 186 KB). **O aperto é a interna.** O erro da estimativa é grande; o painel escreve o valor real no monitor serial a cada 60 s.

## 7. Qualidade dos testes

Na segunda passada, mais 600 roteiros sorteados, agora com o cofre recusando gravações ao acaso: nenhuma falha. A troca proposital de trechos abaixo é da primeira passada e não foi repetida.

Troquei de propósito 41 trechos importantes, um de cada vez, **numa cópia**, e vi se algum teste reclamava.

| | Pegos | Escaparam |
|---|---|---|
| Na primeira passada (testes do autor e V1 a V7) | 29 | 12 |
| Depois dos testes V8 a V16 | 39 | 2 |

Os que escapavam e agora são pegos: chave solta no registro; prazo total da foto; foto por `http://`; foto grande demais em bytes; aviso acima de 64 KB; painel adulterado mandando no principal; código de pareamento que não vence; segundo painel que guarda a chave; valor antigo do espelho depois de uma queda (perderia um toque); chamada antes da hora certa.

Os 2 restantes não são furos: outra conferência faz o mesmo trabalho (dimensões da foto; resposta da chave antiga).

**O que os testes não veem.** Nada em `firmware/src` é executado por teste nenhum. As falsas respondem sempre no formato esperado e numa tarefa só: disputa entre tarefas, filas cheias e TLS só existem na placa. A nuvem falsa foi escrita pela mesma pessoa que leu a documentação; se a leitura estiver errada, os dois erram juntos.

## 8. Primeira gravação: vai ou não vai

**A versão padrão é segura para gravar com pinos não confirmados?** *Provavelmente sim, sem garantia.* Ela não grava eFuse, não usa os pinos da flash, da PSRAM nem do USB, liga a luz de fundo apagada, limita o som a ~58 % e mantém a proteção de queda de tensão. O risco que resta é elétrico: se um dos 12 pinos que `placa.h` usa como saída estiver ligado a uma saída de outro componente, os dois brigam. Por isso, conferir antes.

**VAI, se todos forem verdade:**

1. A placa liga no USB com o programa de fábrica e a etiqueta foi fotografada.
2. `esptool flash_id` mostra ESP32‑S3, flash de 16 MB e PSRAM de 8 MB.
3. Cópia completa da flash original salva: `esptool read_flash 0 0x1000000 original.bin`.
4. Pinos de `placa.h` iguais aos do esquema ou do exemplo do vendedor **daquele** modelo.
5. Comando exato: `pio run -d firmware -e painel -t upload`.
6. Chave da Tuya **de teste, que você consiga cancelar**.
7. Primeira ligação sem alto‑falante nem bateria, só USB, com o monitor serial aberto.

**NÃO VAI, se qualquer um acontecer:**

- PSRAM ausente ou não octal, flash diferente de 16 MB, ou pinos que não batem.
- Alguém for usar `painel_cifrado` agora. Só depois de H3 e H4 aprovados.
- Depois de gravar: placa ou regulador esquentando, ou cheiro. Desligar na hora.
- Reinício em laço (agora também por travamento de 60 s): parar, guardar o texto do monitor e voltar a cópia original.

**Antes de pendurar:** medir M6 (≥ 40 KB livres e bloco ≥ 16 KB por 24 h) e deixar 7 dias ligado na bancada.

## 9. Só a placa prova

Tela, toque e som nos pinos reais; memória interna com tudo ao mesmo tempo; HTTPS e avisos com a Tuya de verdade; se a campainha avisa o toque e entrega a foto; formato JPEG dela; correções A4, M3, M4, M5, B1, B4, B8, B9 e B11; o cofre cheio de verdade; Wi‑Fi caindo e voltando; portal no iPhone e no Android; painéis pela rede local; falta de luz durante gravação; dias ligado sem travar.
