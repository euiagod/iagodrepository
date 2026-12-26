# Painel da casa (ESP32‑S3, 480×320)

Luzes, tomadas e campainha da conta Tuya numa tela de parede, com até três painéis conversando entre si.
O desenho completo está em `docs/03-arquitetura.md`. Aqui ficam os comandos e os limites.

**Situação:** o programa compila e passa nos testes no computador. **Nunca rodou numa placa nem falou com a Tuya de verdade.**

## Ver no computador

Abra `simulador/publicado/index.html` no navegador. É um arquivo só, funciona sem internet e usa uma casa de mentira. Toque e deslize na tela como se fosse o dedo, no celular ou no computador. Ao lado (embaixo, no celular) ficam os botões que criam as situações: tocar, sem internet, chave vencida, dois painéis…

## Rodar tudo

Precisa de `cmake`, `ninja`, `g++`, `python3`, Node 22 com Playwright e Chromium, PlatformIO 6.2.0 e Emscripten 7.0.5.

```bash
EMSDK=/caminho/do/emsdk PIO=pio ./verificar.sh   # testes, firmware, simulador e aceitação pela tela
./verificar.sh --sem-firmware                    # mais rápido
./verificar.sh --cifrado                         # também a versão com chave cifrada
```
Registros em `build/registros/`; imagens das telas em `simulador/capturas/`.

Uma parte de cada vez:
```bash
bash ferramentas/baixar_deps.sh
cmake -S firmware/teste -B build/teste -G Ninja && ninja -C build/teste && ./build/teste/testes
emcmake cmake -S simulador -B build/wasm -G Ninja && ninja -C build/wasm
NODE_PATH=$(npm root -g) node --test simulador/teste/*.test.js
pio run -d firmware -e painel
```
Mudou `sdkconfig.defaults`? Apague `firmware/sdkconfig.painel*` (são gerados), senão a mudança não vale.
Criou um arquivo `.cpp` novo no firmware? Rode `touch firmware/CMakeLists.txt` antes, para o ESP‑IDF enxergá‑lo.

## Gravar na placa

1. **Confira os pinos.** `firmware/src/placa.h` foi copiado da placa parecida JC3248W535. **Não estão confirmados** para a sua (o anúncio diz JC4832W535). Siga a seção 9 do doc 03 antes.
2. `pio run -d firmware -e painel -t upload && pio device monitor -d firmware`
3. Na tela, "Abrir configuração". No celular, entre na rede mostrada e preencha Wi‑Fi (2,4 GHz) e chave. Nos outros painéis, use o código do primeiro em vez da chave.

`painel` guarda a chave **sem cifra**: quem tiver a placa na mão consegue lê‑la. Use uma chave que você possa cancelar.
`painel_cifrado` cifra, mas no primeiro boot **grava um eFuse do chip, para sempre**. Só depois de a placa estar aprovada.
Para passar de `painel` para `painel_cifrado`, apague a placa antes (`pio run -d firmware -e painel_cifrado -t erase`) e use uma chave **nova**: a antiga ficou gravada sem cifra.

## Onde mexer

| O quê | Onde |
|---|---|
| Cores (dia e noite), raios, letras, espaços, durações e curvas | `firmware/components/ui/tema.h` |
| Textos | `firmware/components/ui/textos_ptbr.cpp` |
| Telas | `firmware/components/ui/telas/`, peças em `pecas.cpp`, troca de tela em `ui.cpp` |
| Atualizar sem recriar objetos, animações, colunas e réguas | `firmware/components/ui/arvore.cpp` (decisões em `docs/06-frontend.md`) |
| Letras e ícones | `ferramentas/gerar_fontes.sh` |
| O que cada cena faz | `kAjuste` em `firmware/components/nucleo/estado_ui.cpp` |
| Imagens de todas as telas | `docs/previa/telas-finais/`, geradas por `ferramentas/galeria.js` e `folhas.py` |
| Contrato tela ↔ núcleo | `firmware/components/nucleo/estado_ui.h` e `capacidades.h`: a tela lê `EstadoUi` e manda `Intencao` |
| Outra fonte de aparelhos | `IFonteAparelhos` em `nucleo/fonte.h`, entregue por `Nucleo::acrescentar_fonte()` |
| Pinos | `firmware/src/placa.h` |

### Automação no simulador (`window.casa`)

`montar('um'|'dois'|'sozinhos'|'novo')`, `ritmo(0)` para o relógio, `avancar(ms)`, `estado(i)`, `tela(i)` (alvos e textos visíveis; `animando` diz se algo ainda se move; `guarda`, se a tela recém-aberta ainda ignora toques), `assentar(i)` (anda até parar), `tocar(id, i)`, `toque(x, y, i)`, `arrastar([x,y],[x,y], i)`, `intencao({tipo…}, i)`, `cenario({tipo…}, i)`, `extra(i)` (sons, brilho, pedidos, registro, `memoria` em uso e `medidas` de quadros e área redesenhada), `zerarMedidas(i)`. `i` é o painel, 0 ou 1.

Na placa, as mesmas medidas saem no monitor serial a cada 10 s.

## O que não existe ou não foi provado

- **Home Assistant: não implementado.** Só o encaixe para uma segunda fonte. O segundo deck é uma grade de blocos deste próprio painel.
- **Vídeo ao vivo da campainha:** não há; só foto. Se a campainha avisa o toque e aceita o pedido de foto, só ela dirá.
- **Tela:** o fabricante do driver diz que este modo exige mandar o quadro inteiro. A LVGL redesenha só o que mudou, mas o envio é sempre completo: cerca de 15 ms por quadro **em teoria**, sem medida real. `kPararNaUltimaLinha` em `placa.h` é uma experiência desligada.
- **Temperatura do ambiente:** precisa de um sensor na conta da Tuya, escolhido em Ajustes › Aparelhos e cômodos. O painel não tem termômetro próprio e não inventa valor. Leitura sem novidade por 6 h aparece como "antiga"; esse prazo é uma suposição.
- **Sensores e luzes** são reconhecidos pelo que declaram (nome do código, tipo, escala e unidade). Um código fora do comum pode não ser reconhecido.
- **Cor da luz:** a documentação consultada não descreve o formato. O painel só oferece cor quando reconhece o formato no valor que o aparelho já informou (12 letras hexadecimais ou h/s/v em JSON). A escala de 255 ou 1000 no JSON é deduzida e falta conferir com uma lâmpada real.
- **Também sem prova real:** Wi‑Fi, página de configuração no celular, som, toque, HTTPS com a Tuya, painéis pela rede local, memória livre e uso contínuo.
- O painel não tem teclado: chave, nome e cidade são digitados no celular.
- Os prazos marcados `[S]` em `nucleo/tempos.h` são suposições.

## Créditos

Clima: [Open‑Meteo.com](https://open-meteo.com/), licença CC BY 4.0, uso não comercial. É opcional: sem cidade escolhida, nada é pedido. Só o nome digitado e as coordenadas aproximadas da cidade são enviados.
Letras Inter 4.1: SIL OFL 1.1. Ícones Material Design Icons 7.4.47 (Pictogrammers): Apache 2.0. Nenhuma letra ou símbolo da Apple é usado. LVGL, ArduinoJson, doctest: MIT. Mbed TLS: Apache 2.0.
