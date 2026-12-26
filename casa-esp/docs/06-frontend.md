# 06. Interface

26/12/2026. Como a tela ficou, por quê, e o que só a placa pode provar.
Todas as telas: `previa/telas-finais/`. Para tocar: `previa/simulador-v3.html`.
Medidas feitas no simulador (LVGL 9.6.1, o mesmo código da placa, relógio controlado). **Nenhuma é velocidade da placa.**

Segue o desenho aprovado em `previa/visual-apple.png`. Onde contradiz o doc 04, vale este.

## 1. Desenho

| Regra | Como ficou |
|---|---|
| Sem contornos | Fundo preto, peças em grafite; o que separa é o tom |
| Ligado | Peça clara, com a bolha do ícone colorida |
| Título grande e abas | Casa, Painel, Porta e Ajustes. Dentro de uma tela, título no centro e "voltar" azul com o nome de onde se veio |
| Luz | Colunas verticais de brilho e de tom do branco (cheia = quente); nove cores prontas; chave verde no alto |
| Campainha | Foto na altura toda, com o aviso por cima como notificação. A foto sem nada por cima fica em Porta |
| Repouso | Data, hora grande e notificações, como tela de bloqueio |
| Listas | Agrupadas, com quadradinho colorido no ícone |
| Perigo | Texto e botão vermelhos em excluir, remover e restaurar |

Valores em `firmware/components/ui/tema.h`. Os cinzas foram ajustados em 2 ou 3 níveis em relação ao desenho porque a tela tem 16 bits de cor, e o cinza original saía esverdeado.

**Letras:** 14 px só em texto secundário e nas abas; 16 px ou mais no resto. **Alvos:** 56 px ou mais, menos estes:

| Alvo | Tamanho |
|---|---|
| Abas de baixo; cenas e Apagar | 52 de altura |
| "Voltar", chave e botão de ajustes no alto | 54 de altura; o de ajustes tem 52 de largura |
| Botão de ajustes dentro da peça | 48 de largura |
| Cores na lista de "mais" | 48 × 48 |

**Saíram:** a escolha entre âmbar e azul‑violeta, o arco, as abas Branco/Cor e o trilho de matiz. Para uma cor fora das nove, hoje só pelo aplicativo.

## 2. Cenas, previsão e noite

### Cenas

Aparecem no cômodo que tem lâmpada. Mexem só nas lâmpadas daquele cômodo e só no que cada uma declara. Valores em `kAjuste`, `nucleo/estado_ui.cpp`.

| | Claro | Cinema | Noite |
|---|---|---|---|
| Lâmpada com brilho | 100% | 15% | 5% |
| Tom do branco, se houver | 60% (entre neutro e frio) | o mais quente | o mais quente |
| Só cor, sem branco (matiz/saturação/brilho) | 40/10/100 | 30/70/15 | 25/90/5 |
| Lâmpada sem regulagem | liga | desliga | desliga |

- Lâmpada sem regulagem marcada "Não incluir em Apagar tudo" não é desligada pela cena.
- O que já está certo não gera pedido. Na sala de teste, Cinema custou 6 pedidos.
- Enquanto espera, o botão gira. Só fica marcado quando **todas** confirmaram. Falha vira aviso: "Cena Claro: 1 de 2 luzes. Faltou: Abajur."
- São quatro valores fixos por cena, sem tela para editar.

### Previsão

Open‑Meteo, campos `weather_code`, `temperature_2m_max` e `temperature_2m_min` do dia, no mesmo pedido do clima atual. O Painel mostra três dias; sem eles, só o tempo de agora. Sem cidade, o lugar vira relógio.
**Não conferido ao vivo:** a API respondeu apenas que o limite diário do endereço tinha acabado. O formato vem da documentação.

### Noite

Das 20h às 6h, hora local, o que está ligado aparece mais escuro. Desliga em Ajustes › Este painel. Sem hora certa, vale a aparência de dia.

## 3. Movimento

Área é a parte da tela redesenhada por quadro. As linhas marcadas com * foram medidas de novo neste desenho; as outras são da primeira versão e servem só de ordem de grandeza.

| Movimento | Valor no `tema.h` | Quadros | Área média | Área máxima |
|---|---|---|---|---|
| Parado* | – | 0 a 2 em 5 s | – | – |
| Apertar | 90 ms, volta em 160 | 6 | 21% | 36% |
| Acender, a partir do ícone | 260 ms | 12 | 18% | 18% |
| Abrir cômodo* | 220 ms + conteúdo | 17 | 61% | 100% |
| Abrir luz* | 220 ms + conteúdo | 18 | 58% | 100% |
| Voltar* | 180 ms | 14 | 39% | 100% |
| Trocar de aba* | igual a voltar, sem crescer | 13 | 39% | 100% |
| Coluna seguindo o dedo* | direto | 29 em 600 ms | 3% | 3% |
| Página seguindo o dedo | direto | 18 | 81% | 81% |
| Campainha entrando* | 380 ms | 26 | 65% | 100% |
| Campainha pulsando* | 1600 ms | 20 por segundo | 19% | 19% |

A luz só acende depois da confirmação. **Reduzir animações** zera tudo; **Transições simples** tira só os movimentos de tela inteira. Sem desfoque, sombra ou mistura transparente de tela inteira.

`arvore.cpp` compara a tela pedida com a que existe e só toca no que mudou. Por isso o estado que chega no meio de um arrasto não puxa o valor, cada gesto manda um envio só, e a campainha interrompe sem enviar nada.

## 4. Memória

| | Rodada anterior | Agora |
|---|---|---|
| RAM fixa, `painel` | 45 740 B | 45 732 B |
| Flash, `painel` (cabem 4 194 304 B) | 1 933 991 B | 1 929 995 B |
| RAM fixa, `painel_cifrado` | 46 356 B | 46 348 B |
| Flash, `painel_cifrado` | 1 943 339 B | 1 939 395 B |
| Em uso no simulador, tela inicial | 62 952 B (primeira versão) | 62 976 B |
| Em uso no simulador, cômodo | 53 552 B (primeira versão) | 58 040 B |

A LVGL aloca na PSRAM (`firmware/src/memoria_lvgl.cpp`) e só recorre à RAM interna se ela faltar.

## 5. Testes

`verificar.sh --cifrado` completo: 122 testes do núcleo e 49 da interface passam.

Novos: `t_cenas.cpp`, previsão e noite em `t_clima.cpp`; na tela, cenas, noite, convite para criar cômodo e colunas da luz.

Alterados porque o desenho ou a regra mudou:

| Teste | Mudança |
|---|---|
| `mao.js`, `conferir` | Alvo mínimo de 48 px só na lista da seção 1, 56 no resto (era 56, e 64 nos principais); letra mínima de 14 px (era 18) |
| Arco de intensidade, T12 e arrastos | Mesmas provas, numa coluna vertical |
| Trilho de matiz e abas da luz | Trocados por cores prontas e pela régua deitada em "mais" |
| Cor de destaque | Retirado com a função; no lugar, a noite |
| Foto inteira | Conferida em Porta, onde nada fica por cima |
| P17 | Agora exige "Apagar tudo" e proíbe "Desligar tudo" |
| Cartão de luz ligada | Mostra a intensidade ("20%") em vez de "Ligada" |
| Cômodos por página | Peça de 56 px ou mais (era 64) |
| `t_decks.cpp` | O deck padrão mudou para clima, aparelho e última visita; as regras da grade usam um deck cheio próprio |
| Caminhos | Porta e Ajustes são abas: não têm "voltar" |

Galeria: `node ferramentas/galeria.js <pasta>` e `python3 ferramentas/folhas.py <pasta> <saída> <fonte.ttf>`.

## 6. Só a placa prova

1. **Fluidez.** O driver envia o quadro inteiro mesmo quando pouco muda. O monitor serial mostra intervalos e tempo de envio a cada 10 s.
2. **Custo da LVGL na PSRAM**, mais lenta que a interna.
3. **RAM interna livre** com Wi‑Fi, HTTPS e foto ao mesmo tempo.
4. **Leitura** a 1–2 m, principalmente as letras de 14 px, e os degraus nos degradês.
5. **Toque** nos alvos de 48 a 54 px.
6. **Luz real:** se 5% ainda acende, escala de cor e faixa do branco.

## 7. Em aberto

- Quem já tinha escolhido aparelhos no Painel mantém a grade antiga guardada; o novo padrão só aparece onde nada foi escolhido.
- Quem já tem `firmware/sdkconfig.painel` gerado precisa apagá‑lo uma vez para a memória nova valer.
- O doc 07 cita `simulador-v2.html`, que foi retirado; está no histórico do git.

## 8. Correções do teste de usuário (doc 07)

Só comportamento, gestos e palavras. O que cada gesto faz ficou em `acoes.cpp`, e as regras do dedo em `dedo.cpp`, separados das telas; o desenho novo não mexeu nisso.

### Regras do dedo

| Regra | Valor |
|---|---|
| Tela ou diálogo que acabou de abrir ou fechar não aceita toque | `mov::kGuarda`, 450 ms. "Voltar" continua valendo em tela que acabou de abrir; rolar também |
| Aviso da campainha não aceita toque logo que aparece | `mov::kGuardaCampainha`, 700 ms |
| Toque começado antes da troca | ignorado até o dedo soltar |
| Régua deitada (intensidade na lista, tom, cor) | encostar não muda nada. Depois de 8 px se decide: para o lado muda o valor; para cima ou para baixo rola a lista e nada é enviado. Um toque sem arrastar vale ao soltar |
| Gesto interrompido | o valor volta e nada é enviado |

Os tempos são estimativas; ajustar com o dedo na placa.

### Regra da campainha (substitui "outro aviso até 10 s depois é o mesmo toque", do doc 03)

1. Com o aviso **aberto**, outro toque em até 10 s continua sendo o mesmo.
2. Depois de alguém **fechar**, qualquer toque novo avisa de novo, mesmo segundos depois.
3. O mesmo aviso entregue de novo pela nuvem, com o horário igual ao de um dos quatro últimos, é ignorado sempre.
4. Em dois painéis, fechar em um não fecha no outro, e o próximo toque avisa nos dois.

**O que se perde:** se a campainha mandar dois avisos do mesmo aperto com horários diferentes e a pessoa fechar entre um e outro, o painel toca duas vezes. É de propósito: melhor avisar duas vezes do que perder uma visita.

**Visita não vista.** Se o aviso some sozinho, o repouso e o Início mostram "Alguém tocou às 13:00", e o sino ganha um ponto, sem vermelho nem faixa. Some ao abrir "Últimos toques", e em todos os painéis. Fechar ou silenciar já conta como visto. Fica só na memória: desligar o painel apaga a marca, como já apagava o histórico. No contrato: `visto` em cada toque e a intenção `ver_toque`.

### Sem internet

Quando os avisos ao vivo caem antes de completar 40 s, o núcleo agora confere por REST em 1,5 s. As conferências seguintes esperam 15 s, 30 s, 1 min… até 15 min, então uma conexão instável não gera tempestade: 101 pedidos em 24 h no pior caso simulado (eram 95). O caso medido pelo validador (V3) segue em 485.

### Itens do relatório

| Item | Situação |
|---|---|
| P1 a P8, T5, T17, T20, T30, T44 | Corrigidos, com teste |
| P9 | "Desligando 4 aparelhos…", depois "Tudo desligado." ou "Desliguei 3 de 4. Faltou: Luz da sala." |
| P10 | Fora do cômodo, a falha aparece com o nome: "Abajur: não deu certo." |
| P11 | O aviso de chave recusada abre a tela que troca a chave |
| P12 | "Cor" só aparece se a lâmpada tiver cor; "Não perturbe" em português |
| P13 | "O que aparece no Painel"; a palavra "deck" saiu da tela |
| P14 | "A senha do Wi‑Fi da sua casa não funcionou. Entre de novo na rede abaixo e confira." |
| P15 | O aviso da campainha abre a configuração dela. Sem cômodos, a Casa convida a criar um; o cômodo vazio leva a escolher os aparelhos |
| P16 | "Ligada · pode ter mudado"; onde não cabe, "Ligada?". O Início segue a mesma regra |
| P17 | Luz se **apaga** ("Apagar tudo", como no desenho aprovado); configuração se **exclui**, **remove** ou **restaura**, com botão vermelho |
| P18 | Pede confirmação antes de trocar a campainha. O toque antigo vale até ensinar o novo, e a pergunta avisa |
| P19 a P22 | Eram de gosto sobre o desenho antigo, que foi trocado |
| Duas frases soltas | O código do outro painel agora diz onde digitar; "plano B no guia" virou uma instrução |

### Testes desta rodada

- Novos: `firmware/teste/t_usuario.cpp` (10) e `simulador/teste/usuario.test.js` (17). Rodados antes do conserto, falharam 8 e 16. Os outros três já passavam: impedem que o conserto quebre a regra dos 10 s, crie tempestade de pedidos ou estrague o arrasto para o lado.
- Alterados pela troca de texto: "Digite este código…", "Sem controle disponível" e "Senha do Wi‑Fi incorreta" em `aceitacao.test.js`.
- O dedo de mentira agora espera a guarda acabar antes de tocar, como faria uma pessoa. Os testes de toque duplo não esperam.
- `verificar.sh --cifrado` completo: 115 testes do núcleo e 47 da interface passam. Firmware: RAM fixa 45 740 B e flash 1 933 991 B (com cofre cifrado, 46 356 B e 1 943 339 B).
