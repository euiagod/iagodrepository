# 07. Teste de usuário

26/12/2026. Testado: `docs/previa/simulador-v2.html` (SHA‑256 `89bbe24a…`), cópia congelada. Nenhum código foi alterado.

## 1. Veredito

**O painel é bonito, claro e honesto com as luzes, mas ainda não está pronto para a parede.** Acender, apagar, regular intensidade e escolher cor funcionam sem explicação. Em nenhum momento uma luz apareceu ligada antes da confirmação.

O que segura a aprovação são situações comuns: um toque duplo apaga uma luz sem querer, uma rolagem muda o brilho e um toque de campainha pode se perder. Nenhum exige refazer o desenho.

| | Quantidade |
|---|---|
| Critérios T1–T48 | 43 passam, 3 com ressalva, 2 não passam, 0 sem teste |
| Problemas | 7 bugs, 11 atritos, 4 de gosto |

**Como testei.** Primeiro, com mouse real nas coordenadas vistas nas capturas, antes de ler os documentos. Depois, os critérios com roteiros próprios sobre o motor extraído da mesma página, tocando por coordenada e com relógio controlado. Cada bug foi repetido ao menos duas vezes. Os papéis de dono, visita e parente com vista fraca foram simulados por mim. **Não houve pessoas reais.**

## 2. O que funciona

| Função | Resultado | Observação |
|---|---|---|
| Ligar e desligar luz | Funciona com ressalva | Resposta em 20 ms; toque duplo no cômodo aciona a luz (P1) |
| Intensidade no arco | Funciona | 1% a 100%, um envio por gesto, dedo fora da borda não quebra |
| Intensidade na lista de ajustes | Não funciona bem | Rolar muda o brilho (P2); com a luz apagada, não acende (P6) |
| Cor e tom do branco | Funciona com ressalva | Ótimo na fita; nas lâmpadas da casa padrão, "Cor" não leva a cor nenhuma (P12) |
| Apagar tudo | Funciona com ressalva | Confirma antes e conta falhas; quase não mostra progresso (P9) |
| Segundo deck | Funciona com ressalva | Deslizar e incluir é fácil; tirar é confuso (P13) |
| Mudar aparelho de cômodo | Funciona | O caminho está em Ajustes, não no próprio cômodo |
| Campainha com e sem foto | Funciona com ressalva | Muito boa quando nada atrapalha; ver P3 e P4 |
| Silenciar e fechar | Funciona | Volta para onde a pessoa estava |
| Última visita | Funciona com ressalva | Ninguém é avisado de que houve uma (P5) |
| Cidade e clima | Funciona com ressalva | Digitar a cidade exige abrir a configuração e parar as luzes |
| Cor de destaque e reduzir animações | Funciona | Troca na hora, mesmo conteúdo |
| Primeira configuração | Funciona com ressalva | Erros claros, exceto o de senha (P14); depois dela, falta orientação (P15) |
| Chave vencida | Funciona com ressalva | Tela clara; depois de "Agora não", o aviso não leva à solução (P11) |
| Sem Wi‑Fi | Funciona | Aviso e recusa corretos |
| Sem internet | Não funciona sempre | Pode dar a mensagem errada por quase 15 min (P7) |
| Dois painéis | Funciona | Mudança no segundo em menos de 1 s; reserva assume |

## 3. Problemas, por prioridade

### Corrigir antes de tudo

**P1. Bug: tocar duas vezes em um cômodo liga ou desliga um aparelho.**
- Passos: no Início, tocar duas vezes na Sala, com 60 a 400 ms entre os toques.
- Esperado: só abrir a Sala.
- Observado: a Sala abre e o segundo toque apaga a "Luz da sala". Aconteceu em 20 de 20 tentativas, em quatro pontos da tela, e em 2 de 2 no navegador. No Escritório, o segundo toque muda a intensidade.
- Toque duplo é hábito comum de quem tem pouca prática.
- Captura: `previa/teste/01-toque-duplo.png`

**P2. Bug: rolar a lista com o dedo sobre a faixa muda o brilho.**
- Passos: Sala › controles da luz › ícone de ajustes › arrastar para cima, começando na faixa "Intensidade", à direita.
- Esperado: a lista rola.
- Observado: a lista não rola, a intensidade vai de 50% para 86% e o comando é enviado. Repetido 5 vezes.
- A faixa ocupa o meio da tela, justamente onde o dedo começa a rolar.
- Captura: `previa/teste/02-rolar-muda-brilho.png`

**P3. Bug: um toque dado enquanto a campainha chega fecha o aviso.**
- Passos: tocar a campainha e, 200 a 400 ms depois, tocar onde estava a engrenagem.
- Esperado: o aviso continua, porque a pessoa mirava outra coisa.
- Observado: o toque cai em "Fechar". Com 150 ms ou menos há proteção; com 200 ms, já não há. Repetido 5 vezes.

**P4. Bug de projeto: depois de "Fechar", um novo toque em até 10 s é ignorado.**
- Passos: tocar, fechar, tocar de novo entre 2 e 8 s após o primeiro.
- Esperado: avisar de novo.
- Observado: sem tela, sem som, sem registro. Com 11 s, avisa.
- É a regra "outro aviso em até 10 s é o mesmo toque". Ela serve com o aviso aberto, mas não depois de fechado. **Somado ao P3, a visita some sem deixar pista.**

**P5. Atrito grave: ninguém fica sabendo de uma visita perdida.**
- Passos: tocar a campainha, não atender e esperar 3 min.
- Esperado: um sinal no relógio ou no Início, como "Alguém tocou às 13:00".
- Observado: tela normal; o sino não muda. A visita só aparece no deck Painel ou tocando no sino.
- Captura: `previa/teste/05-visita-perdida.png`

**P6. Bug: com a luz apagada, a faixa muda o número e não acende.**
- Passos: abajur apagado › controles › ícone de ajustes › tocar na faixa.
- Esperado: acender, como fazem o arco e os botões 10/50/100%.
- Observado: vai a 66% e continua "Desligada". A faixa também fica âmbar cheia, com cara de ligada. Repetido 2 vezes.

**P7. Bug: "Sem internet" pode demorar quase 15 minutos.**
- Passos: ligar o painel e cortar a internet entre 8 e 30 s depois.
- Esperado: aviso em até 40 s (T17).
- Observado: fica em "Sem avisos ao vivo. A campainha pode não tocar aqui". A mensagem certa só veio após **14 min 53 s**, medido uma vez até o fim. Em outras 10 repetições, não tinha vindo após 3 min 20 s. Com queda a partir de 50 s, veio em 22 s; com internet que volta por 30 s e cai de novo, em 46,5 s.
- Nesse período o botão tenta, espera 6 s e diz "Não deu certo".
- Captura: `previa/teste/04-sem-internet-mensagem-errada.png`

**P8. Bug: o aviso mais importante da configuração aparece cortado.**
- Passos: Ajustes › "Wi‑Fi e chave", ou Clima › "Digitar a cidade".
- Esperado: "…Luzes e campainha param enquanto ela estiver sendo testada."
- Observado: "Luzes e campainha param enquanto ela e…". Acontece sempre.
- Captura: `previa/teste/03-aviso-cortado.png`

### Corrigir em seguida (atritos)

**P9. "Apagar tudo" parece não ter feito nada.** Após confirmar, os cartões levam cerca de 1 s para mudar, sem "Desligando…". No deck Painel, sem aparelhos fixados, **nada** aparece quando dá certo. Se um falha, diz "Desliguei 3 de 4. Confira os que faltam.", sem dizer qual.

**P10. Falha some quando se sai do cômodo.** Tocar em uma luz, voltar ao Início, e o comando falhar: nenhum aviso, em 2 tipos de falha. A tela não mente, mas a pessoa vai embora achando que funcionou.

**P11. O aviso de chave recusada não ajuda a resolver.** Tocar nele não faz nada. É preciso adivinhar Ajustes › Wi‑Fi e chave.

**P12. "Cor" sem cor.** Nas lâmpadas da casa padrão, a lista oferece Branco, Cor e Cena, mas escolher Cor não abre paleta nenhuma. A causa é que a lâmpada falsa anuncia o modo sem o controle de cor. Convém esconder a opção nesse caso. Ali também aparece **"Do not disturb"**, em inglês.

**P13. Tirar um aparelho do deck é confuso.** O caminho é Ajustes › "Blocos dos decks" › "Coluna 1, linha 2" › "Deixar livre". "Deck" não aparece em nenhum outro lugar; a aba se chama "Painel".

**P14. "Senha do Wi‑Fi incorreta" fica logo acima da senha do painel.** Dá a entender que a senha errada é a `8812785060` da tela, e a orientação "No celular, entre na rede" some. Sugestão: "A senha do Wi‑Fi da sua casa não funcionou. Entre de novo na rede abaixo."

**P15. Depois da configuração, a pessoa fica sozinha.** Aparece um único cartão "Aparelhos" e "Campainha ainda não configurada", que não abre a configuração. Nada convida a criar os cômodos.

**P16. "Pode ter mudado" apaga o estado.** Sem avisos ao vivo, a luz recém‑ligada e confirmada mostra "Pode ter mudado" em vez de "Ligada". Resta só a cor, o que contraria a regra da direção visual. Melhor: "Ligada · pode ter mudado". No Início ocorre o oposto: os cartões seguem afirmando "2 ligados".

**P17. "Apagar" quer dizer três coisas:** desligar luzes ("Apagar tudo"), excluir cômodo ("Apagar este cômodo") e zerar o painel ("Apagar tudo deste painel?"). Os botões perigosos têm o mesmo âmbar de "ligado". Sugestão: "Desligar tudo", "Excluir cômodo", "Restaurar painel".

**P18. Qualquer aparelho pode virar campainha com um toque.** Escolhi "Luz da sala" sem pergunta alguma. A tela passou a dizer "Luz da sala", mas a campainha antiga continuou tocando.

### Gosto e detalhes

- **P19.** "Conectando avisos…" por 40 s ao ligar e "Aguarde…" no Painel não dizem o que se espera. "Quase pronto" bastaria.
- **P20.** O "—" dos cômodos ao ligar é honesto, mas estranho para visita.
- **P21.** Com quatro aparelhos no deck, os nomes viram "Luz d…" e "Tomada …". Limite já conhecido no 06.
- **P22.** Ao abrir uma luz, o número conta 44, 67, 77, 80%. É bonito, mas por um instante mostra um valor falso.

Outras palavras que me fizeram parar: "Digite este código no outro painel" (o outro painel não tem onde digitar; é na página do celular) e "Veja o plano B no guia" (qual guia?).

## 4. Tentativas de quebrar

| Tentativa | Resultado |
|---|---|
| 30 toques rápidos na mesma luz | 4 envios, estado final certo |
| 21.000 toques e arrastos ao acaso, em 3 casas, com campainha no meio | Não travou |
| Arrastar para fora da tela | Envia o último valor válido |
| Campainha durante arrasto do arco | Nada é enviado; ao fechar, volta a 80% |
| Campainha no meio de uma transição | Entra limpa |
| 30 aparelhos, 6 cômodos, nomes longos | Tudo alcançável; nomes terminam em "…" |
| Casa vazia ou estranha | Mensagem certa, sem travar |
| 60 dias ligado (relógio simulado) | Luz e campainha funcionam |
| 400 idas e voltas entre telas | Memória da interface estável, perto de 63 KB |
| Sem hora | "--:--", campainha e histórico funcionam |
| Página em celular, 390 × 844 | Cabe, sem rolagem lateral |

**Movimento.** Vi quadros a cada 40 a 80 ms. Acender nasce do ícone, a foto abre do centro e voltar recolhe para o cartão certo. Dá para interromper. O início da abertura do cômodo é um retângulo escuro vazio por 1 ou 2 quadros; aceitável aqui, a conferir na placa.

## 5. Desenho

**Leitura de longe.** Reduzi as capturas para simular boa visão a 1 m e 2 m e visão fraca a 2 m.

| Distância | O que se lê |
|---|---|
| 1 m | Tudo, com esforço nos textos pequenos |
| 2 m | Hora, nome dos cômodos, "Alguém tocou" e o que está aceso |
| 2 m, vista fraca | Hora e cartões acesos; nomes e contagens, não |

Dentro do cômodo, o estado se vê muito bem de longe. No Início, a borda âmbar fina quase some a 2 m: vê‑se que **há** algo ligado, mal se vê **onde**.

**Contraste** (cores do `tema.h`; mínimo do projeto 4,5:1)

| Par | Razão |
|---|---|
| Texto no cartão | 15,5 |
| Texto fraco no cartão | 7,3 |
| Texto e apoio sobre âmbar | 10,8 e 6,2 |
| Texto sobre azul‑violeta | 5,3 |
| **Apoio ("Ligada") sobre azul‑violeta** | **4,05: abaixo do mínimo** |
| **Anel de falha sobre âmbar** | **1,5: quase invisível** |
| Ícone de aparelho apagado no Início | 2,4: fraco |
| Cartão apagado sobre o fundo | 1,15: a forma some em ambiente claro |

**Hierarquia:** muito boa; uma ideia por tela. **Toque:** em 408 caminhos percorridos, nenhum alvo com menos de 56 px nem sobreposto. **Português:** natural e direto na maior parte; as exceções estão em P12 a P19.

## 6. Critérios T1–T48

| T | Resultado | O que vi |
|---|---|---|
| T1 | Passa | Contagem certa em 6,5 s |
| T2 | Passa | "—" antes da leitura |
| T3 | Passa | Mensagem de conta vazia |
| T4 | Passa | 6 cômodos; 30 aparelhos: 28 nos cômodos, campainha e espelho à parte |
| T5 | Ressalva | Não trava, mas o cartão mostra "Sem controle disponí…" |
| T6 | Passa | Outra casa troca todos os nomes |
| T7 | Passa | "Ligando…" em 20 ms; "Ligada" só na confirmação |
| T8 | Passa | "Não consegui confirmar" em 5,4 s; nunca "Ligada" |
| T9 | Passa | "Não deu certo" em 0,4 s |
| T10 | Passa | Termina em "Ligada", em 10,2 s |
| T11 | Passa | 5 toques, 3 envios, final certo |
| T12 | Passa | Um envio por gesto, limites 10 e 1000 |
| T13 | Passa | Teclas independentes |
| T14 | Passa | Muda sozinho |
| T15 | Passa | "Sem sinal", nenhum envio |
| T16 | Passa | Respeita exceção; "Desliguei 3 de 4" |
| T17 | **Não passa** | Certo com queda a partir de 50 s; antes disso, passou de 3 min em 10 de 10 e levou 14 min 53 s no caso medido (P7) |
| T18 | Passa | Esperas de 1,1 a cerca de 60 s, crescentes; relê os estados |
| T19 | Passa | Duas chamadas, tela em 5,6 s, zero pedidos em 3 h |
| T20 | Ressalva | Mensagem certa e luz obedece, mas o cartão nunca diz "Ligada" (P16) |
| T21 | Passa | Mensagem própria, zero pedidos |
| T22 | Passa | Contagem visível, recusa na hora |
| T23 | Passa | Zero pedidos em 24 h simuladas |
| T24 | Passa | Tela, som e texto em 20 ms |
| T25 | Passa | Foto inteira com `ACCEPTED` e `READY` |
| T26 | Passa | Cinco textos certos; fecha em 60 s |
| T27 | Passa | 1 `allocate`, 18 `resolve` |
| T28 | Passa | Nenhum pedido de foto |
| T29 | Passa | Mesma experiência pelo espelho; regra trocada por comando interno |
| T30 | Ressalva | Cumpre o texto; ver P4 com o aviso fechado |
| T31 | Passa | Silencia e volta ao cômodo |
| T32 | Passa | Três toques, candidato certo; "Nenhum aviso chegou" |
| T33 | Passa | 40 mudanças, nenhum toque falso |
| T34 | Passa | Acende sem som |
| T35 | Passa | Guarda 5 |
| T36 | Passa | 0,6 e 0,7 s |
| T37 | Passa | Um `allocate`, foto nos dois |
| T38 | Passa | Silencia os dois |
| T39 | Passa | Aviso em 30 s; reserva assume em 27 s; ao voltar, sobra um conectado |
| T40 | Passa | Sincroniza; só um pede foto; o outro mostra "Sem foto" |
| T41 | Passa | Repetida e alterada recusadas |
| T42 | Passa | Ver seção 5 |
| T43 | Passa | Primeiro toque só acorda |
| T44 | **Não passa** | Aviso cortado (P8), cartão cortado (T5) e texto em inglês (P12) |
| T45 | Passa | Chave marcada não aparece em estado, tela nem mensagens |
| T46 | Passa | Nenhum pedido de rede |
| T47 | Passa | "--:--", campainha funciona |
| T48 | Passa | Quatro resultados com texto certo; chega ao Início |

## 7. O que gostei

- **Não mente.** Anel girando e "Ligando…" até confirmar; volta atrás quando falha.
- O arco: grande, preciso, segue o dedo, com atalhos de 10/50/100%.
- A tela da fita: branco, tom, matiz e cores prontas sem ficar carregada.
- "Alguém tocou" e a foto ocupando quase tudo.
- Voltar sempre no mesmo lugar, e a campainha devolve a tela onde a pessoa estava.
- Mensagens humanas: "A foto não chegou. A campainha pode estar dormindo."
- Dois painéis parecem um só.

## 8. Antes de a placa chegar

1. Ignorar toques no conteúdo novo por cerca de 500 ms depois de abrir um cômodo (P1).
2. Na faixa, decidir pela direção do gesto antes de mudar valor (P2), e acender a luz como no arco (P6).
3. Proteger "Fechar" por cerca de 700 ms (P3) e avisar de novo se o aviso já foi fechado (P4).
4. Mostrar visita não vista no relógio e no Início (P5).
5. Corrigir a detecção de "Sem internet" (P7) e o aviso cortado (P8).
6. Mostrar andamento em "Apagar tudo" e falhas fora do cômodo (P9, P10).
7. Fazer os avisos levarem à solução (P11, P15).
8. Revisar "Apagar", "decks", "Pode ter mudado" e a senha na configuração (P13, P14, P16, P17).

Os tempos dos itens 1 e 3 são sugestões; ajustar com o dedo na placa.

## 9. O que o simulador não diz

- Velocidade real e se as animações engasgam: a placa reenvia a tela inteira.
- Precisão do toque com dedo. Se o vidro gerar toques duplos, o P1 piora.
- Volume e qualidade do som. Só conferi que ele foi acionado.
- Foto real: tamanho, demora e campainha dormindo.
- Tuya: confirmação das luzes, códigos reais, cota e chegada do toque.
- Memória e estabilidade com Wi‑Fi, HTTPS e foto juntos.
- Brilho, ângulo e leitura na parede; minha redução de imagem é uma aproximação.
