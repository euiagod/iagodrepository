# Direção visual

Pedido do dono: **escuro, minimalista e sofisticado**, com **animações e transições bem trabalhadas**.

Referências enviadas (servem de direção, não para copiar):

| Ref. | O que é | O que aproveitar | O que não trazer |
|---|---|---|---|
| A: tablet verde | Painel com fundo em degradê | Hierarquia dos cartões, arco grande de controle, ícone dentro de círculo colorido | Fundo verde vivo, transparência |
| B: tablet grafite | Painel denso em fundo quase preto | **Paleta base**: grafite, borda fina, cor só no que está ativo; número grande com unidade pequena | Densidade: são cerca de 10", a nossa tem 3,5" |
| C: painel pequeno azul | Grade 2×2 + clima + barra inferior | **Estrutura**: o formato mais próximo do nosso; cartão ligado totalmente aceso, desligado apagado | Textos minúsculos, itens demais embaixo |
| D: painel pequeno cinza | Cartões por cômodo | Cômodo com atalhos de ícone, relógio grande com clima | Texto cortado, valores com casas demais |

Síntese: **estrutura da C, paleta da B, arco da A, cômodos da D.**

## Princípios

1. **Uma ideia por tela.** 3,5" não é um tablet: no máximo 4 cartões principais visíveis; o resto em outra página.
2. **A luz é a informação.** Tudo apagado é grafite; o que está ligado acende. O estado se lê a 2 m sem ler texto.
3. **Uma cor de destaque.** Âmbar quente para "ligado". Azul só para frio/ar, vermelho só para problema. Estado nunca só por cor: há também ícone ou texto.
4. **Número grande, unidade pequena.**
5. **Sem dado inventado.** Sem fonte de dado, o bloco não aparece ou mostra o estado vazio.

## Animações e transições

Limite conhecido: segundo a arquitetura, o driver envia sempre o quadro inteiro. O ritmo real só será medido na placa. Animar com intenção, em áreas pequenas, e provar com medição.

| Momento | Comportamento | Duração alvo |
|---|---|---|
| Toque | Cartão responde na hora (leve recuo ou brilho) | até 100 ms |
| Aguardando confirmação | Indicador discreto; nunca aparenta concluído antes da hora | enquanto durar |
| Ligar | A luz "acende" no cartão, do ícone para fora | 200 a 280 ms |
| Falha | Volta ao estado anterior com aviso curto | 250 ms |
| Trocar de deck ou página | Desliza acompanhando o dedo, com desaceleração suave | 220 a 300 ms |
| Abrir cômodo | Conteúdo entra em sequência curta | até 300 ms no total |
| Arco e intensidade | Segue o dedo sem atraso; o número acompanha | contínuo |
| Campainha | Momento principal: a tela acende, anel pulsa, foto surge suave | entrada até 400 ms |
| Repouso | Escurece devagar para um relógio mínimo; toque acorda | 600 ms / 150 ms |

Regras:
- Curvas e durações ficam no arquivo de tema, não espalhadas.
- Toda animação pode ser interrompida e nunca bloqueia o toque.
- Sem desfoque, sombras grandes, transparência de tela inteira ou animação infinita (exceto campainha e espera).
- Haver opção "reduzir animações", com o mesmo conteúdo.
- Alternativa simples para cada transição de tela inteira, ativada por configuração se a placa não acompanhar.
