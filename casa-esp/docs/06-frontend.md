# 06. Interface

26/12/2026. O que mudou na tela e no simulador, por quê, e o que só a placa pode provar.
Medidas feitas no simulador (LVGL 9.6.1, o mesmo código da placa, relógio controlado). **Nenhuma é velocidade da placa.**

## 1. Decisões

| Decisão | Motivo |
|---|---|
| Cômodo aceso é discreto (fundo escuro, ícone e borda na cor). Aparelho aceso é um cartão inteiro na cor | De longe se vê onde há algo ligado; dentro do cômodo, o quê |
| No máximo 4 cartões principais por página; o resto fica em páginas deslizáveis | Nada cortado embaixo e letra legível a 1–2 m |
| Casa e decks são páginas do mesmo gesto | Um movimento só para aprender |
| Luz tem tela própria: arco de intensidade, abas Branco e Cor, trilho de tom, trilho de matiz, seis cores prontas e 10/50/100% | É o uso principal: luz de teto com cor e branco regulável |
| Mexer na intensidade de uma luz apagada também a acende | É o que a pessoa espera; ninguém regula o que não vê |
| Cômodo com uma única luz regulável abre direto nela | Um toque a menos |
| Espaços livres do deck viram um só botão "Escolher aparelhos" ou "+" | Antes, blocos vazios dominavam a tela |
| "Desligar tudo" some da barra quando o deck já tem esse bloco | Estava repetido |
| Foto da campainha em 384 × 288, sem corte nem moldura | É o motivo da tela existir |
| Estado sempre com ícone ou palavra além da cor | Não depende de enxergar cores |

### Atualizar sem recriar

Antes, cada mudança de estado apagava e refazia a tela, o que matava animações e arrastos. Agora `arvore.cpp` compara a tela pedida com a que existe: cada peça tem uma chave, e só o que mudou é tocado. Consequências, todas com teste:

- o dedo no arco manda; o estado que chega no meio não puxa o valor;
- um envio por gesto, ao soltar;
- toque funciona durante qualquer passagem de tela;
- a campainha interrompe um arrasto sem enviar nada, e o dedo que já estava na tela não aperta "Fechar".

### Mudanças no núcleo

- `PainelCfg.destaque` (`ambar` ou `violeta`), guardada com o resto da configuração do painel, com teste em `t_clima.cpp`.
- Regra da campainha, visita não vista e conferência da internet: seção 8.

## 2. Valores de estilo

Tudo em `firmware/components/ui/tema.h`.

| Papel | Âmbar | Azul‑violeta |
|---|---|---|
| Cartão ligado | `#FFB642` | `#5A4DFF` |
| Texto sobre ele | `#181000` | `#FFFFFF` |
| Texto secundário sobre ele | `#523808` | `#E0DDFF` |
| Ícone, borda e texto na cor | `#FFB642` | `#A59EFF` |
| Fundo suave | `#3A2C10` | `#211C4A` |

Troca: Ajustes › Este painel, ou os dois botões ao lado do simulador. Muda na hora, sem sair da tela.

Toque mínimo de 56 px, 64 px nas ações principais. Letra mínima de 18 px. Letras Inter 4.1 e ícones Tabler 3.36.0.

## 3. Movimento

Área é a parte da tela (480 × 320) redesenhada por quadro. Duração medida inclui a entrada do conteúdo e arredonda para passos de 20 ms.

| Movimento | Valor no `tema.h` | Medido | Quadros | Área média | Área máxima |
|---|---|---|---|---|---|
| Parado | – | 1000 ms | 0 | 0% | 0% |
| Apertar cartão grande | 90 ms, volta em 160 | 140 ms | 6 | 21% | 36% |
| Esperando confirmação | volta de 960 ms, em passos de 15° | 580 ms | 20 | 11% | 18% |
| Acender, a partir do ícone | 260 ms | 280 ms | 12 | 18% | 18% |
| Abrir cômodo, a partir do cartão | 220 ms + conteúdo | 340 ms | 16 | 72% | 100% |
| Abrir luz | 220 ms + conteúdo + arco | 400 ms | 18 | 60% | 100% |
| Voltar | 180 ms | 280 ms | 13 | 44% | 100% |
| Arco seguindo o dedo | direto | 600 ms | 29 | 12% | 12% |
| Página seguindo o dedo | direto | 380 ms | 18 | 81% | 81% |
| Página assentando | 260 ms | 280 ms | 12 | 82% | 100% |
| Campainha entrando | 380 ms | 400 ms | 18 | 81% | 100% |
| Campainha pulsando (depois de assentar) | 1600 ms | contínuo | cerca de 21 por segundo | – | 22% |
| Foto aparecendo | 320 ms | 320 ms | 15 | 59% | 72% |
| Fechar campainha | 180 ms | 280 ms | 13 | 27% | 100% |
| Adormecer | 600 ms | 600 ms | 28 | 70% | 100% |
| Acordar | 150 ms | 260 ms | 8 | 84% | 100% |

- Só a campainha e a espera de confirmação se repetem.
- A luz só acende depois da confirmação. Erro mostra anel vermelho, tremor curto e a palavra.
- **Reduzir animações** zera tudo, inclusive o pulso; o gesto de página continua funcionando. **Transições simples** tira só os movimentos de tela inteira.
- Sem desfoque, sem sombra e sem mistura transparente de tela inteira: os escurecimentos trocam cores.

## 4. Memória

| | Antes | Depois |
|---|---|---|
| RAM fixa do firmware | 45 448 B | 45 592 B |
| Flash do firmware | 1 862 671 B | 1 920 471 B |
| Memória em uso no simulador, tela inicial | 45 768 B | 62 952 B |
| Memória em uso no simulador, cômodo | 45 568 B | 53 552 B |

A interface usa mais memória dinâmica. Para não tirar da RAM interna, a LVGL agora aloca na PSRAM (`firmware/src/memoria_lvgl.cpp`) e só recorre à interna se ela faltar. Pequenos vetores da própria interface ainda usam o `malloc` comum. Buffers de envio não mudaram.

## 5. Testes

Novo: `simulador/teste/movimento.test.js`, 15 testes. O dedo de mentira foi para `simulador/teste/mao.js`, usado também pela aceitação.

Testes alterados porque o desenho mudou:

| Teste | Mudança |
|---|---|
| `aceitacao.test.js` | Espera a animação acabar antes de tocar e conferir; troca de página deslizando de lado |
| idem | Alvos novos: `deck` virou `deck/painel` e `deck/casa`; `bloco/1-1` virou `bloco/0-1` (espaço livre único); apagar tudo no Painel é `bloco/2-2` |
| idem | Textos que se dividiram: `21,5` e `°C`, `Umidade` e `58%`, `23°` e `Nuvens`; no cartão do cômodo a temperatura é `21,5°` |
| idem, T12 | Arrasta ao longo do arco, não mais numa barra reta |
| `pagina.test.js` | Mesmos alvos; botões do cenário agora ficam em abas |
| `t_sistema.cpp`, T24/T25 | A foto de exemplo perdeu a moldura vermelha. A prova de foto inteira passou para marcas claras nos quatro cantos; a ordem das cores, para o sol e o céu |

## 6. Só a placa prova

1. **Fluidez.** O driver envia o quadro inteiro mesmo quando pouco muda. Meça no monitor serial, que mostra intervalos e tempo de envio a cada 10 s. Se abrir telas ou deslizar engasgar, ligue "Transições simples".
2. **Custo da LVGL na PSRAM.** Protege a RAM interna, mas a PSRAM é mais lenta. O efeito não foi medido.
3. **RAM interna livre** com Wi‑Fi, HTTPS e foto ao mesmo tempo.
4. **Cores, contraste e leitura** a 1–2 m no painel real, de dia e à noite, e o ângulo de visão.
5. **Toque.** Precisão do arco e do deslize com dedo de verdade.
6. **Luz real.** Escala de cor, faixa de branco e tempo de confirmação. O trilho vai de "Quente" a "Frio" sem mostrar kelvin, porque a lâmpada não informa essa correspondência.

## 7. Em aberto

- Com quatro aparelhos lado a lado no deck, nomes longos terminam em "…".
- O anel vermelho de falha contrasta pouco sobre um cartão âmbar aceso; a frase "Não deu certo" é o sinal principal.
- Quem já tem `firmware/sdkconfig.painel` gerado precisa apagá‑lo uma vez para a memória nova valer.

## 8. Correções do teste de usuário (doc 07)

Só comportamento, gestos e palavras. O desenho não foi trabalhado, porque será trocado. O que cada gesto faz ficou em `acoes.cpp`, e as regras do dedo em `dedo.cpp`, separados das telas, para a nova aparência não mexer nisso.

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
| P15 | **Em parte.** O aviso da campainha abre a configuração dela. O convite para criar cômodos pede lugar no novo desenho |
| P16 | "Ligada · pode ter mudado"; onde não cabe, "Ligada?". O Início segue a mesma regra |
| P17 | "Desligar tudo", "Excluir cômodo", "Restaurar painel". **Falta** a cor própria dos botões perigosos: é aparência |
| P18 | Pede confirmação antes de trocar a campainha. O toque antigo vale até ensinar o novo, e a pergunta avisa |
| P19 a P22 | **Não feitos**: gosto, e o desenho está sendo refeito |
| Duas frases soltas | O código do outro painel agora diz onde digitar; "plano B no guia" virou uma instrução |

Contraste dos cartões e do anel de falha, e borda dos cômodos vista de longe, também ficam para o novo desenho.

### Testes desta rodada

- Novos: `firmware/teste/t_usuario.cpp` (10) e `simulador/teste/usuario.test.js` (17). Rodados antes do conserto, falharam 8 e 16. Os outros três já passavam: impedem que o conserto quebre a regra dos 10 s, crie tempestade de pedidos ou estrague o arrasto para o lado.
- Alterados pela troca de texto: "Digite este código…", "Sem controle disponível" e "Senha do Wi‑Fi incorreta" em `aceitacao.test.js`.
- O dedo de mentira agora espera a guarda acabar antes de tocar, como faria uma pessoa. Os testes de toque duplo não esperam.
- `verificar.sh --cifrado` completo: 115 testes do núcleo e 47 da interface passam. Firmware: RAM fixa 45 740 B e flash 1 933 991 B (com cofre cifrado, 46 356 B e 1 943 339 B).
