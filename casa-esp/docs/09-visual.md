# 09. Três direções visuais

27/12/2026. Proposta de aparência sobre as três estruturas do `08-ux.md`. Nenhum código do produto foi alterado.

**Recomendação: A. Mostrador.** É a mais próxima das referências, usa a estrutura recomendada pela UX e não depende de uma foto ou de muitos aparelhos para ficar bonita.

| | Ideia | Folha | Demonstração |
|---|---|---|---|
| **A. Mostrador** | Um botão de metal torneado, com uma esfera de aço que corre num trilho de luz | `previa/visual/direcao-a.png` | `demo-a.html` |
| **B. Mesa de luz** | A tela é um horizonte: quanto mais alto, mais luz no cômodo | `previa/visual/direcao-b.png` | `demo-b.html` |
| **C. Palco** | A hora é um objeto na parede; a sua lâmpada faz a sombra dela | `previa/visual/direcao-c.png` | `demo-c.html` |

As três telas de início, lado a lado: `previa/visual/comparacao.png`. As demonstrações abrem sem internet e aceitam mouse ou dedo. Nelas, só o controle da luz responde.

## 1. O que as referências têm

| Referência | O que faz parecer produto |
|---|---|
| **Tablet verde** (`bf32aee0`) | O fundo já é luz: vai do claro ao fundo. O arco é grosso, saturado e muito maior que o resto. A foto da entrada é a única textura real da tela |
| **Tablet grafite** (`50a94939`) | Grafite neutro, com cor só onde há valor. Arco laranja contra cinza. Número grande, unidade pequena. Fotos dão vida às bordas |
| **Painel azul** (`ab64c9c2`) | Uma peça acesa inteira, em violeta, contra quatro apagadas. O estado se lê antes do texto |
| **Painel cinza** (`4110356b`) | Moldura com textura de tecido e grafite azulado. Hora e nomes grandes; ícones amarelos só no que está ligado |

**O que há em comum:** uma área saturada domina; o resto recua; a cor significa algo; existe foto ou material de verdade. **O que não trazer:** contornos finos, dezenas de blocos e letra miúda. São telas maiores que a nossa.

**O erro das rodadas recusadas:** retângulos lisos, todos com o mesmo peso, e cor aplicada como enfeite. Nas três propostas, **a cor vem da lâmpada** e o relevo vem de uma cena 3D com luz calculada, não de sombra desenhada.

## 2. A. Mostrador

- **Letra:** Barlow, desenho industrial, de placa e instrumento. 72 no nível, 62 na hora, 168 no repouso; 17 a 21 no texto. Abas em Barlow Semi Condensed 17.
- **Cores:** parede grafite, por volta de `#232323`. Texto `#F4F1EC` e `#B9B4AC`. Luz quente de `#FF8A1C`, na borda, a `#FFE3B4`, no centro. Texto sobre metal claro: `#17140F`.
- **Material:** metal torneado no botão, grafite fosco na parede, tubo difusor no trilho, aço na esfera. A luz do trilho bate no metal conforme o trecho aceso.
- **Forma:** só círculos e cápsulas. Foto com raio 12. Ícones cheios ou de traço 2,4.
- **Estado sem cor:** trilho vazio, esfera no começo e a palavra "Apagada". Nos cômodos, traço para cima é ligado; traço para baixo é apagado.
- **Movimento assinado:** a esfera rola e o trilho acende atrás dela. 520 ms para acender, 300 ms para apagar. Ao arrastar, segue o dedo.

## 3. B. Mesa de luz

- **Letra:** Instrument Serif em hora, nível, cômodos e trilho; de 25 a 184. Instrument Sans 600 de 18 a 20 para dados.
- **Cores:** noite marrom quase preta, com azul frio quando a luz apaga. Luz em três tons: `#FFE0A6`, `#FFAB3F`, `#EF7F2D`. Texto `#F3EBDF` no escuro e `#1C0E05` na luz.
- **Material:** papel translúcido com fibras, aceso por trás.
- **Forma:** canto reto e nenhuma caixa. O trilho não tem ícones, só palavras. As nove cores formam um bloco único.
- **Estado sem cor:** altura do horizonte, número e palavra. O texto troca de tom exatamente na linha, então o nível pode cruzá-lo.
- **Movimento assinado:** o horizonte nasce e se põe. 620 ms para subir, 380 ms para descer.

## 4. C. Palco

- **Letra:** League Spartan 500 e 600, geométrica e pesada, para funcionar como objeto. Hora com 152; textos de 17 a 31.
- **Cores:** parede cor de barro escuro, números cor de osso. A lâmpada aquece tudo; sem ela, fica só um azul-cinza de noite. Texto `#F2E6D4` e `#1D130C`.
- **Material:** gesso fosco. Números, teclas e nichos têm volume e sombra reais.
- **Forma:** blocos com raio 6. Ícones cheios, sem traço.
- **Estado sem cor:** a tecla inclina, como interruptor de parede; a sombra some; a palavra muda. Na Casa, cômodo ligado é um nicho iluminado por dentro.
- **Movimento assinado:** a luz entra rasante, sobe, e a sombra da hora varre a parede. 700 ms para acender, 420 ms para apagar.

## 5. Ajustes na estrutura da UX

Textos, funções e áreas de toque foram mantidos. Mudou o seguinte:

| Onde | Mudança | Motivo |
|---|---|---|
| A, apagada | A esfera aparece no começo do trilho; o desenho da UX não mostrava ponteiro | Convida a arrastar |
| B, trilho | Sem ícones | A palavra em 25 px já basta, e a tela fica mais calma |
| B, campo | A luz sangra até as bordas; o toque continua na área original | Tira a aparência de caixa |
| C, Início | Arrastar sobre a tecla da luz também regula. É atalho; "Ajustar" continua valendo | Ver a cena mudar é o melhor da proposta |
| C, ao acender | **A decidir com a UX.** Na demonstração, a hora continua no palco em vez de abrir a régua | Senão a régua esconde a luz chegando |

## 6. Dá para fazer na placa?

As imagens são simulações feitas no computador. **Nada foi medido na placa.** As contas abaixo são estimativas.

O driver envia sempre a tela inteira, em pelo menos 15 ms (`03-arquitetura.md`). Animar área pequena poupa cálculo, não envio. A meta realista é de 15 a 30 quadros por segundo.

| | Como fazer | Espaço sem compressão | Risco |
|---|---|---|---|
| **A** | Fundos prontos por tela, trilho com `lv_arc` e imagem, 9 mapas de luz que se somam, esfera em imagem | cerca de 2,3 MB | **Médio.** Somar a luz a cada quadro pode pesar. Saída: ao arrastar, mover só trilho e esfera; atualizar o reflexo ao soltar |
| **B** | Uma textura de papel e degradês calculados | cerca de 0,2 MB | **Médio.** Muda uma área grande a cada quadro. É a que mais pode mostrar faixas de cor |
| **C** | Fundo, dez algarismos em cada posição, com sombra, e estados claro e escuro | de 3 a 4 MB | **Alto.** A sombra muda conforme a posição do número. A varredura precisa de poses prontas; mudar a cor exige recalcular |

- **Partição:** o programa usa 1,9 MB de uma partição de 4,2 MB. As imagens de A e C precisam de uma partição própria.
- **65 mil cores:** as telas foram convertidas para RGB565 em 480 × 320. Com pontilhado, os degradês ficaram contínuos. Sem ele, aparecem faixas e manchas de cor nas três. O pontilhado precisa valer também para o que é calculado na hora.
- **Tela IPS:** nenhum fundo é preto puro. O brilho de fundo do IPS deve reduzir o contraste das sombras de C e dos cinzas de A. Só a placa mostra quanto.
- **Reflexo colorido:** nas prévias a cor da lâmpada tinge o metal. Isso exige recalcular a imagem a cada troca de cor, não a cada quadro.
- **Repouso:** escurecer pela luz de fundo, sem redesenhar.

## 7. Conferência

- Contraste medido por programa nas 18 telas, sobre os pontos atrás de cada texto: ao menos 4,5 para 1, descontados os 3% piores. O número grande de B foi conferido só a olho. A hora em relevo de C foi medida em amostras da face e da parede ao lado; para chegar a 4,5, a parede escurece e a face clareia quando a luz é fraca.
- Nenhuma letra abaixo de 17 px. Nenhum texto cortado ou sobreposto.
- Nível conferido também em 8% e 100%, e em 30% em B.
- Todas vistas em tamanho cheio e em 276 px de largura, perto do tamanho real.
- **Não houve teste com pessoas.** Falta ver na parede, a 2 m e à noite.

A foto da porta é um exemplo gerado em 3D. Não há pessoa real nela.

## 8. Licenças

Barlow, Barlow Semi Condensed, Instrument Serif, Instrument Sans e League Spartan: SIL Open Font License 1.1, que permite embarcar no aparelho. Cada fonte deve levar seu texto de licença. Ícones, texturas, objetos e foto foram criados para este projeto, sem banco de imagens. O 3D foi calculado com Blender; a licença dele não alcança as imagens geradas.
