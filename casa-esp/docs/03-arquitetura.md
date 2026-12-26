# 03 — Arquitetura do sistema

Feita em 26/12/2026, sobre `02-verificacao.md` (que manda quando há diferença) e `01-exploracao.md`.

**Marcas usadas:** **[S]** = suposição, ninguém confirmou. **[E]** = estimativa. **[MEDIDO]** = rodei aqui, neste computador. **[HW]** = só o aparelho real responde. Tudo sobre a API da Tuya vem da seção 6 do doc 02 e aparece como "02 §6.x".

---

## 1. Resumo em uma página

Cada painel é uma telinha de parede com botões grandes. Ele conversa com a Tuya pela internet, do mesmo jeito que o aplicativo do celular faz.

```
  Lâmpadas e tomadas ──┐
                       ├── nuvem da Tuya ── seu Wi-Fi ── PAINEL PRINCIPAL ──┬── painel 2
  Campainha ───────────┘   (já existe)                    (o primeiro)      └── painel 3
```

**O que ele faz**
- Mostra os cômodos. Você toca em "Sala" e liga a luz.
- Quando alguém toca a campainha, a tela acende, toca um som e aparece "Alguém tocou". A foto entra alguns segundos depois, se a campainha enviar.
- Com três painéis, o que você faz em um aparece nos outros.

**O que já é seguro construir:** controlar luzes e tomadas, se elas forem Tuya e aparecerem na sua conta.
**O que só saberemos com a campainha na mão:** se o aviso do toque chega ao painel e se a foto vem. O sistema aceita três jeitos de receber o toque. Trocar entre os dois primeiros é mudar uma configuração na tela; o terceiro exige outro programa (seção 3.4).
**O que ele não faz:** vídeo ao vivo e conversa com o visitante. Para isso, continue usando o aplicativo.

**O celular entra uma única vez**, na instalação, para digitar a senha do Wi-Fi e a chave da Tuya. Depois não é mais usado.

**Se algo der errado, o painel conta.** Ele nunca escreve "ligada" sem a Tuya confirmar. Sem internet, sem foto ou com a chave vencida, a tela diz isso em português.

**Antes de o painel chegar**, dá para usar tudo no navegador: um simulador roda o mesmo programa e a mesma tela, com uma casa de mentira.

---

## 2. Decisões e peças

### 2.1 Plataforma escolhida: ESP-IDF via PlatformIO

| Peça | Versão fixada | Papel |
|---|---|---|
| PlatformIO Core | 6.2.0 | Comando único para compilar e gravar |
| Plataforma `espressif32` | 6.13.0 (traz **ESP-IDF 5.5.3**) | Base do firmware |
| LVGL | 9.6.1 | Tela, no ESP **e** no navegador |
| `espressif/esp_lcd_axs15231b` | 2.1.1~1 | Tela e toque |
| `espressif/esp_websocket_client` | 1.9.0 | Avisos em tempo real |
| `espressif/esp_new_jpeg` | 1.0.2 | Foto |
| `espressif/mdns` | 1.16.1 | Achar painéis na rede |
| `bblanchon/arduinojson` | 7.4.3 | JSON no núcleo |
| doctest | 2.5.3 | Testes no computador |
| Emscripten | 7.0.5 | Leva o núcleo e a tela para o navegador |

**[MEDIDO]** Neste contêiner:
- Um projeto de prova com LVGL, driver da tela, WebSocket, HTTPS, pacote de certificados, `esp_new_jpeg` e NVS **compilou até o `firmware.bin`** em 359 s, com download. Repetido com `mdns`, `arduinojson`, conferência da validade dos certificados e NVS cifrada por HMAC: também compilou (843 KB de flash, 90 KB de RAM estática). **Compilar não prova que funciona na placa.**
- LVGL 9.6.1 + C++ **compilou para WebAssembly** em um arquivo de ~490 KB, rodou no Node, desenhou 480×320 e abriu duas instâncias (dois painéis).
- `espressif32` sem versão fixa instala a 9.0.0 (ESP-IDF 6.1). **Fixar a 6.13.0.** O `pioarduino` 55.03.35 falhou aqui por certificado do proxy; não é necessário.

| Opção | Por que sim / não |
|---|---|
| **ESP-IDF via PlatformIO** | **Escolhida.** Controla a memória do TLS na PSRAM, a criptografia da NVS e os certificados. O driver oficial da tela é componente ESP-IDF. O TuyaOpen-Core, se for preciso, tem guia para ESP-IDF 5.x |
| Arduino via PlatformIO | Mais exemplos, mas as opções do sistema vêm prontas, e aqui três conexões TLS e a PSRAM precisam ser ajustadas |
| ESPHome | Ótimo com Home Assistant, que não temos. A API `sk-`, a foto e a sincronia virariam componentes próprios de qualquer forma |

### 2.2 As outras decisões

1. **Um só código para a lógica e um só para a tela.** `nucleo/` (C++ puro) e `ui/` (LVGL) não incluem nada do ESP-IDF. O simulador é esse código em WebAssembly, e não uma imitação em HTML. O que o usuário-testador vê é o que o painel desenha.
2. **O núcleo não espera nem bloqueia.** Recebe eventos, devolve pedidos. Roda sozinho em testes, com relógio falso.
3. **A nuvem falsa responde textos no formato do 02 §6.** Assim a leitura das respostas também é testada, não só os botões.
4. **Painel principal + secundários** (seção 6.7), com "cada um por si" como alternativa por configuração.
5. **Toque é uma regra configurável**, aprendida apertando a campainha (seção 3.4). Nenhum código de campainha fica fixo no programa.
6. **Nada de aparelho, cômodo ou marca no código.** A lista vem da API. "Escritório, Sala, Cozinha" são só sugestões ao criar cômodos e dados do simulador.

### 2.3 Quem conversa com quem

```
  ui/ (LVGL) ──intenções──▶ nucleo/ ──pedidos──▶ portas: Http, Ws, Lan, Som, Tela, Jpeg, Cofre
      ▲                        │  ▲                      │
      └──── EstadoUi ──────────┘  └────── eventos ───────┘
  portas no ESP: firmware/src/      portas no navegador: simulador/ (casa falsa)
```

### 2.4 Árvore de arquivos

```
casa-esp/
├── .gitignore                  ← criar: .pio/, managed_components/, sdkconfig.painel, build/
├── docs/
├── firmware/
│   ├── platformio.ini          ← env "painel"
│   ├── CMakeLists.txt, sdkconfig.defaults, particoes.csv, dependencies.lock
│   ├── src/                    ← só ESP32
│   │   ├── main.cpp            ← tarefas, filas, liga as portas ao núcleo
│   │   ├── idf_component.yml   ← versões da tabela acima
│   │   ├── placa.h             ← TODOS os pinos (um único lugar)
│   │   ├── tela_axs15231b.cpp, toque.cpp, som_i2s.cpp, brilho.cpp
│   │   ├── porta_http.cpp, porta_ws.cpp, porta_jpeg.cpp
│   │   ├── porta_lan.cpp       ← marco 5
│   │   ├── cofre_nvs.cpp, relogio_sntp.cpp
│   │   └── portal.cpp          ← Wi-Fi e chave, só na configuração
│   ├── lib/
│   │   ├── nucleo/             ← C++17 puro, sem ESP-IDF, sem LVGL
│   │   │   ├── modelo.h        ← dados
│   │   │   ├── portas.h        ← interfaces
│   │   │   ├── nucleo.{h,cpp}  ← liga as máquinas de estado
│   │   │   ├── conexao, comando, campainha, regra_toque, foto   (.h/.cpp)
│   │   │   ├── orcamento.{h,cpp}     ← cota, prioridade, espera crescente
│   │   │   ├── tuya_protocolo.{h,cpp} ← monta pedidos e lê respostas (02 §6)
│   │   │   ├── lan_protocolo.{h,cpp}
│   │   │   ├── contrato_json.{h,cpp} ← EstadoUi → JSON, JSON → intenção
│   │   │   └── redator.{h,cpp}       ← apaga segredos dos registros
│   │   └── ui/                 ← LVGL puro
│   │       ├── ui.{h,cpp}, tema.h, textos_ptbr.h
│   │       ├── telas/          ← um arquivo por tela da seção 4
│   │       └── fontes/         ← geradas com acentos
│   └── teste/                  ← CMake + doctest, roda com g++
└── simulador/
    ├── CMakeLists.txt          ← compila nucleo + ui + falsos com Emscripten
    ├── src/ponte_wasm.cpp      ← funções exportadas (seção 5.4)
    ├── src/nuvem_falsa.{h,cpp} ← casa de mentira
    ├── src/pagina.html         ← moldura: 1 ou 2 painéis + controles do teste
    ├── teste/                  ← aceitação T1… com Node
    └── publicado/index.html    ← resultado, um arquivo só
```
Atenção: o `.gitignore` da raiz ignora `dist/`; por isso a saída chama `publicado/`.

**Não testado:** se `lib/ui` enxerga a LVGL baixada como componente do ESP-IDF. Se não enxergar, mover `nucleo` e `ui` para `firmware/components/`, sem mudar o conteúdo.

---

## 3. Interfaces, dados e máquinas de estado

Os trechos são esboço: nomes e tipos valem como contrato, o corpo é do programador.

### 3.1 Dados (`modelo.h`)

```cpp
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace casa {
using Ms = int64_t;                       // tempo desde que ligou
using Valor = std::variant<bool, int64_t, std::string>;

enum class FaseComando { Ocioso, Enviando, Aguardando, Falhou, SemConfirmacao };
enum class TipoControle { Liga, Faixa, Opcao, SoLeitura };

struct Controle {
  std::string codigo;                     // vem do "model"; nunca fixo no código
  std::string nome;
  TipoControle tipo = TipoControle::SoLeitura;
  int64_t minimo = 0, maximo = 0, passo = 1;
  std::vector<std::string> opcoes;
  std::optional<Valor> confirmado;        // último valor dito pela Tuya; vazio = desconhecido
  std::optional<Valor> desejado;          // só enquanto há comando pendente
  FaseComando fase = FaseComando::Ocioso;
};

struct Aparelho {
  std::string id, nome, categoria, categoria_nome, comodo_id;
  bool online = false;
  bool oculto = false;
  std::string principal;                  // código do liga/desliga mostrado no cartão
  std::vector<Controle> controles;
};
struct Comodo { std::string id, nome; int ordem = 0; };

enum class EstadoConexao {
  SemConfiguracao, ConectandoWifi, SemWifi, AcertandoHora, SemInternet,
  Validando, ChaveInvalida, RegiaoDesconhecida, Limitado, SemTempoReal,
  SemPrincipal, Pronto
};

enum class Comparacao { QualquerMudanca, Igual, Subiu };
struct RegraToque {                       // "o que conta como toque"
  std::string aparelho_id, codigo;
  Comparacao comparacao = Comparacao::Subiu;
  std::optional<Valor> alvo;              // só para Igual
};

enum class EstadoFoto { Nenhuma, Pedindo, Aguardando, Baixando, Pronta, Indisponivel };
enum class MotivoSemFoto { Nenhum, SemConsentimento, SemCampainha, Recusada, TempoEsgotado,
                           ErroBaixar, FormatoNaoSuportado, SemConexao, Limite };
struct Toque {
  std::string id;                         // aleatório; igual em todos os painéis
  int64_t quando_epoch_ms = 0;
  EstadoFoto foto = EstadoFoto::Nenhuma;
  MotivoSemFoto motivo = MotivoSemFoto::Nenhum;
  bool atendido = false;
};
}  // namespace casa
```

Regras:
- **`confirmado` vazio é "não sei"**, e a tela mostra "—". Nunca assumir "desligada".
- **Qual código é o liga/desliga** (o `model` não diz): entre os `bool` com `accessMode` `rw` ou `wr`, preferir `switch_led`, depois `switch`, depois códigos que contêm `switch`. Vários `switch_N` viram vários controles. Se não houver nenhum, o cartão mostra "Sem controle disponível". O usuário pode trocar em Ajustes.
- **Escrita permitida só em `bool`, `value` e `enum`** nesta versão, respeitando `min`, `max` e `step`. A tela mostra porcentagem; o núcleo converte.
- **Cômodo é um mapa local** `aparelho → cômodo`, salvo no painel. As rotas de casas e cômodos existem (02 §6.3), mas o formato da resposta não está documentado. A importação automática só entra depois de capturar uma resposta real (H2). Até lá, aparelho novo fica em "Sem cômodo".
- **Campainha:** a categoria `sp` serve só para sugerir. Quem escolhe é o usuário.

### 3.2 Portas (`portas.h`)

```cpp
#pragma once
#include "modelo.h"
#include <cstddef>

namespace casa {
using IdPedido = uint32_t;
enum class Prioridade { Comando, Foto, Confirmacao, Sincronia };

struct PedidoHttp {
  IdPedido id = 0;
  bool post = false;
  std::string url, corpo;
  bool com_chave = true;                  // false ao baixar a foto: a chave NUNCA vai a outro domínio
  uint32_t limite_ms = 8000, max_bytes = 262144;
  Prioridade prioridade = Prioridade::Sincronia;
};
struct RespostaHttp {
  IdPedido id = 0;
  int status = 0;                         // 0 = não houve resposta
  int retry_after_s = -1;
  std::vector<uint8_t> corpo;
};
enum class SituacaoWs { Abriu, Fechou };

struct IHttp { virtual ~IHttp() = default; virtual void enviar(PedidoHttp) = 0; virtual void cancelar(IdPedido) = 0; };
struct IWs   { virtual ~IWs() = default;   virtual void abrir(const std::string& url) = 0; virtual void fechar() = 0; };
struct IRelogio { virtual ~IRelogio() = default; virtual Ms agora() = 0; virtual int64_t epoch_ms() = 0; /* 0 = sem hora */ };
struct IAleatorio { virtual ~IAleatorio() = default; virtual void preencher(uint8_t*, size_t) = 0; };
struct ISom  { virtual ~ISom() = default;  virtual void campainha(int volume) = 0; virtual void parar() = 0; };
struct ITela { virtual ~ITela() = default; virtual void brilho(int pct) = 0; };
struct IJpeg { virtual ~IJpeg() = default;
  // Falso se não for baseline ou se passar dos limites. Saída RGB565.
  virtual bool decodificar(const std::vector<uint8_t>& jpeg, int max_l, int max_a,
                           std::vector<uint16_t>& pixels, int& largura, int& altura) = 0; };
struct ICofre { virtual ~ICofre() = default;
  virtual std::optional<std::string> ler(const char* nome) = 0;
  virtual bool gravar(const char* nome, const std::string& valor) = 0;
  virtual void apagar_tudo() = 0; };
struct ILan  { virtual ~ILan() = default;  virtual void enviar(const std::string& painel, const std::string& quadro) = 0; };

struct Portas { IHttp& http; IWs& ws; IRelogio& relogio; IAleatorio& aleatorio;
                ISom& som; ITela& tela; IJpeg& jpeg; ICofre& cofre; ILan& lan; };
}  // namespace casa
```
As portas HTTP e WS recebem o segredo do cofre, dentro das portas do ESP (`src/`). A chave não passa pelo `PedidoHttp`, logo não aparece se alguém registrar o pedido.

### 3.3 Núcleo e provedores (`nucleo.h`)

```cpp
#pragma once
#include "portas.h"
#include <functional>
#include <memory>

namespace casa {
struct EventoNuvem { std::string aparelho_id, codigo; Valor valor; int64_t quando_ms = 0; };

struct IControle { virtual ~IControle() = default;       // luzes e tomadas
  virtual void listar() = 0;
  virtual void ler_modelo(const std::string& id) = 0;
  virtual void ler_estado(const std::string& id) = 0;
  virtual IdPedido comandar(const std::string& id, const std::string& codigo, const Valor&) = 0; };

struct IFonteToque { virtual ~IFonteToque() = default;   // quem avisa que tocaram
  using AoTocar = std::function<void(int64_t quando_ms)>;
  virtual void ao_tocar(AoTocar) = 0;
  virtual void evento(const EventoNuvem&) = 0; };

struct IFonteFoto { virtual ~IFonteFoto() = default;     // quem busca a imagem
  struct Resultado { EstadoFoto estado; MotivoSemFoto motivo; std::string url; };
  virtual void pedir(const std::string& campainha_id, std::function<void(Resultado)>) = 0;
  virtual void cancelar() = 0; };

struct EstadoUi;                                         // espelho do JSON da seção 5
struct Intencao;                                         // idem

class Nucleo {
 public:
  explicit Nucleo(Portas portas);
  ~Nucleo();
  void iniciar();
  void passo();                                          // chamar a cada volta, sem bloquear
  void ao_wifi(bool conectado);
  void ao_http(RespostaHttp);
  void ao_ws(SituacaoWs, int codigo_fechamento);
  void ao_ws_texto(const std::string&);
  void ao_lan(const std::string& painel, const std::string& quadro);
  void executar(const Intencao&);
  const EstadoUi& estado() const;                        // "rev" muda quando algo muda
 private:
  struct Interno;
  std::unique_ptr<Interno> p_;
};
}  // namespace casa
```

**Tarefas no ESP [S, ajustar medindo]:** `app` (núcleo + LVGL, núcleo 1, sem travas entre eles); `http_api` e `http_imagem` (núcleo 0; separadas para uma foto lenta não segurar a luz); a do WebSocket; `som`. Todas falam com `app` por fila. **Só `app` toca no núcleo e na LVGL.**

### 3.4 Fontes do toque e da foto

| Fonte do toque | Como funciona | Troca | Situação |
|---|---|---|---|
| **A. Aviso direto** | Regra sobre a própria campainha, vinda do WebSocket | Configuração | [HW] |
| **B. Espelho** | Automação no app: "tocou → liga interruptor virtual", e depois de alguns segundos desliga. A regra observa o interruptor | Configuração | [HW] |
| **C. TuyaOpen** | O painel vira aparelho Tuya | **Outro firmware** | Só se A e B falharem |
| **Lan** | Outro painel ou ajudante avisa pela rede | Configuração | Marco 5 |
| **Falsa** | Botão do simulador e "Testar campainha" | — | Pronta desde o início |

A e B são **a mesma classe `FonteToqueRegra`** com aparelhos diferentes. Prefira interruptor virtual: uma tomada real também dispara quando alguém a liga. Se usar tomada, ela deve ficar só para isso.

**C não convive com o cliente `sk-` no mesmo firmware**, até haver medição de memória. Consequência honesta: exige um painel dedicado que recebe o toque e avisa o principal pela rede. Com um painel só, C só é possível se a medição permitir.

**Aprender a campainha** (Ajustes → Campainha): o usuário escolhe a campainha, aperta "Começar" e toca **3 vezes**, quando a tela pedir. O painel lista os códigos que mudaram nas três e em nenhum momento de silêncio. O usuário confirma um. Valor repetido ou texto → `QualquerMudanca`; `bool` → `Subiu`.

**Regra `Subiu`:** conta quando o valor vira `true`. Se o valor anterior for desconhecido, conta só se o evento for recente.
**Evento velho:** ignorar se `time` tiver mais de 60 s em relação ao relógio **[S]**. Se não houver `time` ou relógio, aceitar.
**Repetição:** outro aviso até 10 s depois é o mesmo toque **[S]**.

| Fonte da foto | Situação |
|---|---|
| **`FotoCapturaIpc`** (02 §6.5) | Documentada para câmeras; na campainha é [HW] |
| **`FotoFalsa`** | Simulador e testes |
| Foto do evento (rota D) | Fora desta versão; caberia em `IFonteFoto` |
| **`SemFoto`** | Se o teste H7 falhar: "Alguém tocou", sem prometer imagem |

### 3.5 Máquina de estados: conexão

| Estado | Entra quando | Sai para |
|---|---|---|
| `SemConfiguracao` | Sem Wi-Fi ou chave salvos | `ConectandoWifi`, após o portal |
| `ConectandoWifi` | Ligou ou perdeu a rede | `AcertandoHora`; após 20 s, `SemWifi` |
| `SemWifi` | Não conectou | Tenta com espera crescente |
| `AcertandoHora` | Wi-Fi ok | Hora certa → `Validando`; 30 s sem hora → `SemInternet` |
| `Validando` | Hora certa | `devices/all` com `success: true` → `SemTempoReal` até o WS abrir |
| `RegiaoDesconhecida` | Prefixo fora da tabela 02 §6.1 | Só com chave nova. **Nunca adivinhar** |
| `ChaveInvalida` | Código 1010 em duas chamadas, com 5 s entre elas | Chave nova, "Tentar de novo" ou uma tentativa a cada 6 h |
| `SemInternet` | 3 falhas seguidas de rede ou TLS | Tenta com espera crescente |
| `Limitado` | 429 | Fim de `Retry-After` (sem ele, 60 s) |
| `SemTempoReal` | REST ok, WS fechado | WS aberto **por 40 s** → `Pronto` |
| `Pronto` | REST e WS ok | — |
| `SemPrincipal` | Secundário sem sinal do principal por 30 s | Sinal voltou |

- **Conectar no WebSocket não prova nada.** Com chave inválida ele aceita e fecha após ~30 s com 1008 (02 §6.6). Por isso valida-se antes por REST e só se declara "tempo real" após 40 s abertos ou o primeiro evento válido. Nesse intervalo o aviso é discreto ("Conectando avisos…"), não um erro.
- **Fechou com 1008:** consultar `devices/all`. Se der 1010, a chave morreu. Se der certo, a causa é outra, **talvez limite de conexões**: ficar em `SemTempoReal`.
- **1002, 1003, 1008, 1011** são fatais no documento. O painel não insiste: tenta uma vez a cada 30 min e no botão. É um desvio consciente, porque ninguém fica olhando o painel.
- **Outros fechamentos:** 1, 2, 4… até 60 s, com variação aleatória de ±20%.
- **Reconectou:** um `devices/all` e o `detail` dos aparelhos visíveis, no máximo uma vez por minuto. Toques perdidos **não são recuperáveis**; o painel avisa o período.
- **Sem tempo real por mais de 10 s:** estados viram "podem estar desatualizados" e a tela diz que a campainha está sem aviso.

### 3.6 Máquina de estados: comando

```
 Ocioso ─toque─▶ Enviando ─"success": true─▶ Aguardando ─WS ou detail confirma─▶ Ocioso
                    │                            │
                    └─erro──▶ Falhou             └─não confirmou──▶ SemConfirmacao
```
- **Durante a espera** o botão vai para a posição desejada, mas com aparência de pendente e o texto "Ligando…". **Nunca "Ligada".**
- **Confirmação:** valor igual ao desejado pelo WS. Sem ele, `detail` 2 s depois do aceite e, se preciso, mais uma vez 3 s depois.
- **Sem confirmação em ~6 s:** volta ao último valor confirmado e avisa "Não consegui confirmar".
- **Erro ou tempo esgotado no envio:** fazer um `detail`. Se o valor já for o desejado, confirmar (o comando pode ter chegado). Se não, voltar e avisar "Não deu certo".
- **Se até o `detail` falhar:** voltar ao último confirmado e marcar o aparelho como desatualizado.
- **Tocar de novo durante a espera:** guardar só o último pedido e enviá-lo depois. No máximo um envio por controle.
- **Intensidade:** enviar só ao soltar o dedo.
- **Aparelho offline:** o botão não envia e mostra "Sem sinal".
- **Grupo** ("Apagar tudo"): um envio a cada 500 ms, com resultado parcial honesto: "3 de 4 apagadas".

### 3.7 Máquina de estados: campainha

```
 Livre ─toque─▶ Tocando ─Silenciar─▶ Tocando (sem som) ─Fechar ou 60 s─▶ Livre
                   │
                   └ foto: Pedindo ▶ Aguardando ▶ Baixando ▶ Pronta
                               └────────┴────────────┴─────▶ Indisponivel(motivo)
```
1. **t = 0:** acordar a tela, tocar o som, mostrar "Alguém tocou". Isso não espera a foto.
2. **Pedir a foto uma vez**, por um só painel, se houver consentimento: `allocate` com `pic_count` 1. `REJECTED` → `Recusada`.
3. **t = 2 s:** `resolve`. Enquanto `NOT_READY`, repetir a cada 2 s até 30 s; depois 3 vezes a cada 3 s.
4. **Pronta só se `decrypt_image_url` existir e não for vazia**, seja o status `ACCEPTED` ou `READY`.
5. **Baixar** sem o cabeçalho da chave, só `https://`, até 512 KB **[S]**, em até 10 s.
6. **Aviso fecha 60 s** após o toque ou 30 s após a foto chegar, o que for mais tarde.

- **Fechar antes não cancela a foto**: ela vai para "Últimos toques".
- **Novo toque com o aviso aberto** (depois dos 10 s): toca o som de novo e soma no contador. Só pede outra foto se a anterior terminou e já faz 20 s.
- **"Silenciar" em um painel silencia todos.** "Fechar" vale só para aquele.
- **Horário silencioso:** acorda a tela com pouco brilho e sem som.
- **Histórico:** 5 toques, só na memória, com até 1,5 MB de fotos. Some ao desligar. Nenhuma foto é gravada na flash.

### 3.8 Orçamento de pedidos

A cota é desconhecida e a API está em "trial phase". Então:
- **Nunca consultar em repetição** para achar toque ou estado.
- **Ao ligar:** 1 `devices/all` + `detail` por aparelho visível, um por segundo. O `model` fica salvo e é relido a cada 7 dias ou no botão "Atualizar aparelhos". Com 15 aparelhos: ~31 pedidos na primeira vez e ~16 nas seguintes.
- **Teto próprio de 500 pedidos por dia [S, configurável].** Ao chegar nele, param as sincronias; comandos e campainha continuam.
- **Prioridade:** comando, foto, confirmação, sincronia. Mínimo de 500 ms entre comandos.
- **429:** parar tudo pelo `Retry-After`. Comando durante a pausa falha na hora, com explicação. Não entra em fila escondida.
- **Sem tempo real:** `devices/all` a cada 15 min, só para online/offline.
- **Diagnóstico** mostra pedidos de hoje. É assim que descobriremos a cota.

---

## 4. Telas

### 4.1 Medidas

- 480×320 em 3,5" dá ~165 pontos por polegada, ou **6,5 pixels por mm**.
- **Toque:** alvo principal de no mínimo **64×64** (≈10 mm); secundário, **56×56**; espaço de 8 px.
- **De 1 a 2 m** só precisam ser lidos: relógio, "Alguém tocou" e a foto. Usar fonte **≥ 40 px**; relógio de 72 px.
- **De perto (≤ 60 cm):** nomes 24 px, apoio 20 px, **nunca menor que 18 px**.
- Contraste mínimo de 4,5:1. **Estado nunca só por cor**: sempre ícone ou palavra.
- Nome longo: uma linha com "…"; inteiro na tela do aparelho.
- **Fontes:** a embutida da LVGL não traz `ã ç é`. Gerar com `lv_font_conv`, faixas `0x20-0x7E`, `0xA0-0xFF`, `0x2013`, `0x2014`, `0x2026`. Emoji não existe na fonte: remover de nomes vindos da API. Caractere sem desenho não pode virar quadradinho.
- **Animação curta (≤ 200 ms) e pequena.** Nesta tela cada mudança reenvia o quadro inteiro (seção 7.3). Nada animado sem parar, exceto o indicador de espera.

### 4.2 Navegação

```
 Repouso ◀─60 s parado─ Início ─┬─ Cômodo ── Aparelho
    └─toque (só acorda)─▶       ├─ Últimos toques
                                └─ Ajustes ─┬ Wi-Fi e chave ─ Aparelhos e cômodos
 Campainha tocando: por cima de tudo        └ Campainha ─ Este painel ─ Outros painéis ─ Diagnóstico
```
- Voltar fica sempre no canto superior esquerdo, 64×56.
- Em repouso, **o primeiro toque só acorda**; não aciona nada. Exceção: no aviso da campainha todo toque vale.
- Sem gestos escondidos. Listas rolam na vertical.
- Após 60 s parado, volta ao Início em repouso. Enquanto há ajuste pela metade, não.

### 4.3 Lista de telas, estados e textos

Telas usam E (E0–E9); critérios de aceitação usam T (T1–T48).

| Tela | Estados | Textos (pt-BR) |
|---|---|---|
| **E0 Abertura** | ligando | "Ligando…" |
| **E1 Configurar** | esperando celular; testando; erro de senha; chave recusada; região desconhecida; pronto | "Vamos configurar. No celular, entre na rede **{rede}** com a senha **{senha}**." · "Testando…" · "Senha do Wi-Fi incorreta." · "A Tuya não aceitou esta chave. Confira e cole de novo." · "Não reconheço a região desta chave." · "Tudo certo! Encontrei {n} aparelhos." |
| **E2 Início** | normal; carregando; vazio; sem conexão; mais de 3 cômodos (rola) | "Sala" · "2 ligadas" · "Tudo desligado" · "1 sem sinal" · "Buscando aparelhos…" · "Nenhum aparelho nesta conta. Confira se a chave é da mesma conta do aplicativo." |
| **E3 Cômodo** | normal; vazio | "Nada aqui ainda. Escolha os aparelhos em Ajustes." · "Apagar tudo" |
| **Cartão de aparelho** | ligada; desligada; desconhecido; ligando/desligando; sem sinal; falhou; sem confirmação; desatualizado; sem controle | "Ligada" · "Desligada" · "—" · "Ligando…" · "Desligando…" · "Sem sinal" · "Não deu certo" · "Não consegui confirmar" · "Pode ter mudado" · "Sem controle disponível" |
| **E4 Aparelho** | como o cartão, com intensidade e opções | "Intensidade" · "Ajustando…" · "70%" |
| **E5 Campainha tocando** | buscando; com foto; sem foto; teste | "Alguém tocou" · "agora" · "há 20 s" · "Buscando foto…" · "Silenciar" · "Fechar" · "Teste" |
| **E6 Últimos toques** | com e sem foto; vazio | "Hoje, 14:32" · "Sem foto" · "Nenhum toque desde que o painel foi ligado." |
| **E7 Ajustes** | menu | "Wi-Fi e chave" · "Aparelhos e cômodos" · "Campainha" · "Este painel" · "Outros painéis" · "Diagnóstico" |
| **E7a Campainha** | não configurada; escolhendo; aprendendo 1/3 a 3/3; nada chegou; vários candidatos; configurada | "Aperte a campainha agora (1 de 3)." · "Nenhum aviso chegou. Veja o plano B no guia." · "Qual destes é o toque?" · "Testar campainha" · "Mostrar foto de quem toca" |
| **E7b Outros painéis** | sozinho; código à mostra; lista | "Digite este código no outro painel: {código}" · "Se este painel desligar, os outros param. Escolha um reserva." · "Remover painel" |
| **E8 Chave recusada** | tela cheia ao abrir; depois, aviso fixo | "A chave da Tuya venceu ou foi cancelada. Luzes e campainha não funcionam até você colocar outra." · "Trocar chave" · "Tentar de novo" · "Agora não" |
| **E9 Repouso** | hora; hora desconhecida; com aviso | "14:32" · "--:--" · "Campainha sem aviso" |

**Consentimento da foto** (E7a, na primeira vez): "Para mostrar quem tocou, a campainha tira uma foto e envia para a nuvem da Tuya. O painel baixa a foto e não a guarda depois de desligado. Permitir?" — "Permitir" / "Não permitir". Só com "Permitir" o pedido leva `user_privacy_consent_accepted: true`. Sem isso, a foto nem é pedida.

**Confirmação de "Apagar tudo":** "Desligar {n} aparelhos?" — "Desligar" / "Cancelar". Só atinge o que está sabidamente ligado, na tela em que foi pedido. **[S]** Tomadas entram na conta; por isso cada aparelho tem a opção "Não incluir em Apagar tudo".

**Motivos de falta de foto**

| Motivo | Texto |
|---|---|
| `TempoEsgotado` | "A foto não chegou. A campainha pode estar dormindo." |
| `Recusada` | "A campainha recusou o pedido de foto." |
| `SemConsentimento` | "Fotos estão desligadas neste sistema." |
| `SemCampainha` | "Escolha a campainha em Ajustes." |
| `ErroBaixar` / `FormatoNaoSuportado` | "A foto chegou, mas não consegui abrir." |
| `SemConexao` | "Sem internet para buscar a foto." |
| `Limite` | "A Tuya pediu uma pausa. Sem foto desta vez." |

**Faixas de aviso** (uma por vez, a mais grave primeiro)

| Situação | Texto |
|---|---|
| `SemWifi` | "Sem Wi-Fi. Tentando de novo." |
| `SemInternet` | "Sem internet. Os botões não vão funcionar." |
| `SemPrincipal` | "O painel principal ({nome}) está desligado." |
| `Limitado` | "A Tuya pediu uma pausa. Volto em {s} s." |
| `SemTempoReal` | "Sem avisos ao vivo. A campainha pode não tocar aqui." |
| Regra de toque ausente | "Campainha ainda não configurada." |
| Campainha offline | "Campainha sem sinal. Confira a bateria." |
| Reconexão | "Fiquei sem conexão das {h1} às {h2}. Toques nesse período podem não ter aparecido." |

O painel **não sabe distinguir** "dormindo" de "sem sinal". Por isso diz "pode estar dormindo", nunca "está".

### 4.4 Disposição de referência

O front-end pode mudar o visual, não as medidas mínimas nem os estados.

- **Início:** faixa de 40 px (hora, situação); três cartões de cômodo de ~148×192; barra inferior de 72 px com "Campainha", "Apagar tudo", "Ajustes".
- **Cômodo:** topo de 56 px; cartões de ~228×96 em duas colunas. O cartão inteiro liga e desliga; um botão de 56×56 no canto abre os detalhes.
- **Campainha:** faixa de 56 px com "Alguém tocou"; foto em 352×264 embaixo, à esquerda; coluna de 128 px com "Silenciar" e "Fechar". Foto inteira, sem distorcer nem cortar.
- **Este painel fica em: {cômodo}** abre direto nesse cômodo, se o usuário quiser.

---

## 5. Contrato JSON (versão 1)

Uma ideia só: **o núcleo publica o estado, a tela devolve intenções**. No ESP a tela lê a `struct EstadoUi`, sem passar por texto. O JSON é a mesma struct, usado no simulador, nos testes, no diagnóstico e, em parte, entre painéis. Um só arquivo (`contrato_json.cpp`) converte.

Regras: `v` muda se algo quebrar; campo desconhecido é ignorado; `null` = desconhecido; `rev` cresce a cada mudança; horários em epoch ms, `0` se não há hora. **A senha do Wi-Fi da casa e a chave nunca aparecem em `estado`.** A única senha exibida é a temporária da rede do próprio painel, em `portal`.

### 5.1 Estado (núcleo → tela)

```json
{
  "v": 1,
  "rev": 42,
  "hora_ms": 1798300800000,
  "modo": "operacao",
  "painel": { "id": "p1", "nome": "Painel da sala", "papel": "sozinho", "comodo_id": "c1" },
  "conexao": {
    "estado": "pronto",
    "tempo_real": true,
    "desatualizado": false,
    "nova_tentativa_s": null,
    "regiao": "AZ",
    "pedidos_hoje": 37
  },
  "comodos": [
    { "id": "c1", "nome": "Sala", "ordem": 0, "ligados": 1, "desconhecidos": 0, "sem_sinal": 0 }
  ],
  "aparelhos": [
    {
      "id": "falso-luz-1",
      "nome": "Luz da sala",
      "categoria": "dj",
      "icone": "lampada",
      "comodo_id": "c1",
      "online": true,
      "oculto": false,
      "fora_do_apagar_tudo": false,
      "principal": "switch_led",
      "controles": [
        { "codigo": "switch_led", "nome": "Luz", "tipo": "liga",
          "confirmado": true, "desejado": false, "fase": "aguardando" },
        { "codigo": "bright_value", "nome": "Intensidade", "tipo": "faixa",
          "min": 10, "max": 1000, "passo": 1,
          "confirmado": 500, "desejado": null, "fase": "ocioso" }
      ]
    }
  ],
  "campainha": {
    "configurada": true,
    "aparelho_id": "falso-campainha",
    "online": true,
    "fonte": "regra",
    "foto_permitida": true,
    "aprendizado": null,
    "toque": {
      "id": "t-9f2c",
      "quando_ms": 1798300798000,
      "repeticoes": 1,
      "teste": false,
      "som": true,
      "foto": { "estado": "aguardando", "motivo": null, "largura": 0, "altura": 0 }
    }
  },
  "historico": [
    { "id": "t-11aa", "quando_ms": 1798290000000,
      "foto": { "estado": "indisponivel", "motivo": "tempo_esgotado", "largura": 0, "altura": 0 } }
  ],
  "portal": null,
  "outros_paineis": [
    { "id": "p2", "nome": "Painel da cozinha", "papel": "secundario", "ligado": true, "reserva": false }
  ],
  "codigo_pareamento": null,
  "painel_cfg": { "brilho": 80, "volume": 70, "repouso_s": 60, "pede_foto": true, "silencio": { "ativo": false, "de": "22:00", "ate": "07:00" } },
  "avisos": [ { "tipo": "sem_tempo_real", "dados": {} } ]
}
```

Valores permitidos:

| Campo | Valores |
|---|---|
| `modo` | `configuracao`, `operacao` |
| `papel` | `sozinho`, `principal`, `secundario` |
| `conexao.estado` | `sem_configuracao`, `conectando_wifi`, `sem_wifi`, `acertando_hora`, `sem_internet`, `validando`, `chave_invalida`, `regiao_desconhecida`, `limitado`, `sem_tempo_real`, `sem_principal`, `pronto` |
| `tipo` (controle) | `liga`, `faixa`, `opcao` (traz `opcoes`), `so_leitura` |
| `fase` | `ocioso`, `enviando`, `aguardando`, `falhou`, `sem_confirmacao` (as duas últimas duram 5 s) |
| `icone` | `lampada`, `tomada`, `ar`, `campainha`, `outro` |
| `foto.estado` | `nenhuma`, `pedindo`, `aguardando`, `baixando`, `pronta`, `indisponivel` |
| `foto.motivo` | `sem_consentimento`, `sem_campainha`, `recusada`, `tempo_esgotado`, `erro_baixar`, `formato_nao_suportado`, `sem_conexao`, `limite` |
| `portal` | `null` ou `{"passo":"esperando","rede":"","senha":"","expira_s":600,"encontrados":0}` |
| `portal.passo` | `esperando`, `testando`, `senha_wifi_errada`, `chave_recusada`, `regiao_desconhecida`, `pronto` |
| `aprendizado` | `null` ou `{"passo":1,"total":3,"candidatos":[{"aparelho_id":"","codigo":"","vezes":1}]}` |
| `avisos[].tipo` | `sem_wifi`, `sem_internet`, `sem_principal`, `limitado`, `sem_tempo_real`, `campainha_nao_configurada`, `campainha_sem_sinal`, `ficou_sem_conexao` (`dados`: `de_ms`, `ate_ms`), `grupo_parcial` (`dados`: `ok`, `total`) |

O núcleo já entrega os avisos em ordem de gravidade. Só a categoria `dj` é documentada como luz; as demais começam com `outro` e o usuário escolhe o ícone. A foto não viaja no JSON: pede-se pelo `toque.id`.

### 5.2 Intenções (tela → núcleo)

```json
[
  { "v": 1, "tipo": "definir", "aparelho_id": "falso-luz-1", "codigo": "switch_led", "valor": false },
  { "v": 1, "tipo": "apagar_tudo", "comodo_id": null },
  { "v": 1, "tipo": "silenciar", "toque_id": "t-9f2c" },
  { "v": 1, "tipo": "fechar_toque", "toque_id": "t-9f2c" },
  { "v": 1, "tipo": "testar_campainha" },
  { "v": 1, "tipo": "escolher_campainha", "aparelho_id": "falso-campainha" },
  { "v": 1, "tipo": "aprender_campainha", "acao": "comecar" },
  { "v": 1, "tipo": "salvar_regra_toque", "aparelho_id": "falso-espelho", "codigo": "switch_1", "comparacao": "subiu", "alvo": null },
  { "v": 1, "tipo": "permitir_foto", "permitir": true },
  { "v": 1, "tipo": "criar_comodo", "nome": "Cozinha" },
  { "v": 1, "tipo": "renomear_comodo", "comodo_id": "c1", "nome": "Sala de estar" },
  { "v": 1, "tipo": "apagar_comodo", "comodo_id": "c3" },
  { "v": 1, "tipo": "organizar", "aparelho_id": "falso-luz-1", "comodo_id": "c1", "icone": "lampada", "oculto": false, "fora_do_apagar_tudo": false, "principal": "switch_led" },
  { "v": 1, "tipo": "configurar_painel", "nome": "Painel da sala", "comodo_id": "c1", "brilho": 80, "volume": 70, "repouso_s": 60, "pede_foto": true },
  { "v": 1, "tipo": "definir_silencio", "ativo": true, "de": "22:00", "ate": "07:00" },
  { "v": 1, "tipo": "atualizar_aparelhos" },
  { "v": 1, "tipo": "tentar_de_novo" },
  { "v": 1, "tipo": "mostrar_codigo_pareamento" },
  { "v": 1, "tipo": "definir_reserva", "painel_id": "p2", "reserva": true },
  { "v": 1, "tipo": "remover_painel", "painel_id": "p2" },
  { "v": 1, "tipo": "modo_diagnostico", "ativo": true },
  { "v": 1, "tipo": "abrir_portal" },
  { "v": 1, "tipo": "apagar_configuracao" }
]
```
`aprender_campainha.acao`: `comecar` ou `cancelar`. `valor` vai na unidade da API, não em %. Intenção inválida é recusada sem derrubar nada: `{"ok":false,"erro":"aparelho_desconhecido"}`. Outros erros: `json_invalido`, `versao`, `tipo_desconhecido`, `controle_desconhecido`, `valor_fora_da_faixa`, `aparelho_sem_sinal`, `sem_conexao`, `limitado`. Aceita devolve `{"ok":true}`, que quer dizer "recebi", **não** "a luz mudou".

### 5.3 Cenários (só no simulador e nos testes)

```json
[
  { "tipo": "casa", "nome": "padrao" },
  { "tipo": "rede", "wifi": true, "internet": true, "latencia_ms": 400 },
  { "tipo": "ws", "acao": "fechar", "codigo": 1006 },
  { "tipo": "chave", "situacao": "invalida" },
  { "tipo": "limite", "retry_after_s": 30 },
  { "tipo": "aparelho", "aparelho_id": "falso-luz-1", "online": false },
  { "tipo": "mudou_fora", "aparelho_id": "falso-luz-1", "codigo": "switch_led", "valor": true },
  { "tipo": "comando", "comportamento": "aceita_mas_nao_executa" },
  { "tipo": "tocar", "via": "direto" },
  { "tipo": "foto", "comportamento": "pronta_apos_ms", "ms": 5000, "status": "READY" },
  { "tipo": "painel", "painel": 1, "ligado": false },
  { "tipo": "portal_enviar", "resultado": "chave_recusada" },
  { "tipo": "avancar", "ms": 10000 }
]
```
- `casa.nome`: `padrao` (3 cômodos, 8 aparelhos, um interruptor de 2 teclas, campainha, espelho), `vazia`, `grande` (30 aparelhos, 6 cômodos, nomes longos e com acento), `estranha` (sem `switch`, `result: null`, código em texto).
- `chave.situacao`: `valida`, `invalida`, `regiao_desconhecida`, `sem_chave`.
- `ws.acao`: `fechar`, `abrir`, `recusar_1008` (REST segue funcionando).
- `comando.comportamento`: `normal`, `aceita_mas_nao_executa`, `erro`, `sem_resposta`, `executa_sem_responder`.
- `tocar.via`: `direto`, `espelho`, `nao_chega`.
- `portal_enviar.resultado`: `ok`, `senha_wifi_errada`, `chave_recusada`, `regiao_desconhecida` (faz o papel do celular na configuração).
- `foto.comportamento`: `pronta_apos_ms`, `nunca`, `recusada`, `url_vazia`, `erro_baixar`, `progressivo`. `status`: `ACCEPTED` ou `READY`.

A casa falsa **não acessa a rede** e a página não aceita chave real. As fotos de exemplo são ilustrações, não pessoas.

### 5.4 Funções do simulador (`ponte_wasm.cpp`)

| Função | Uso |
|---|---|
| `casa_iniciar(json)` | `{"painel":"p1","papel":"sozinho","configurado":true,"semente":1}` |
| `casa_tick(ms)` | Avança o relógio; a página chama a cada quadro, o teste em saltos |
| `casa_quadro()` | 480×320 em RGB565 |
| `casa_dedo(x, y, apertado)` | Toque |
| `casa_estado()` | JSON da 5.1 |
| `casa_tela()` | `{"tela":"inicio","alvos":[{"id":"comodo:c1","x":8,"y":48,"l":148,"a":192,"texto":"Sala"}]}` |
| `casa_intencao(json)` / `casa_cenario(json)` | 5.2 / 5.3 |
| `casa_lan_sair()` / `casa_lan_entrar(json)` | A página carrega mensagens entre dois painéis |

`alvos` lista todo elemento clicável visível. O testador clica **pelo dedo** nesses alvos, e o teste confere tamanhos sozinho.

**Dois painéis no simulador:** cada painel é uma instância WASM. A nuvem falsa fica na instância do principal; no modo "cada um por si", a página copia os eventos da nuvem para as duas.

---

## 6. Sequências

### 6.1 Ligar o painel
1. Tela acesa com "Ligando…"; ler o cofre. Sem configuração → 6.2.
2. Mostrar o Início com nomes e cômodos salvos e estados "—".
3. Wi-Fi → hora (necessária para conferir certificados) → região pelo prefixo da chave.
4. `GET devices/all`. Se 1010, repetir uma vez e ir à E8.
5. Abrir o WebSocket com `Authorization: {chave}`, **sem** `Bearer`.
6. `detail` de cada aparelho visível, um por segundo. Os "—" viram estados reais.

O WebSocket abre **antes** do passo 6 para não perder mudança no meio. O valor mais novo vence, comparando o `time` do evento com o `t` da resposta do `detail`.

### 6.2 Configurar pela primeira vez
1. O painel cria uma rede Wi-Fi própria, com **senha aleatória mostrada na tela** e QR code.
2. No celular ou computador, abre a página do painel: escolher o Wi-Fi, digitar a senha e colar a chave `sk-`.
3. O painel confere o formato e o prefixo na hora, conecta e valida com `devices/all`.
4. **O resultado aparece na tela do painel**, porque o celular pode cair da rede quando o painel troca de canal.
5. Rede própria desligada. O usuário distribui os aparelhos pelos cômodos.
6. Campainha: escolher, permitir foto, aprender o toque.

A chave se obtém em tuya.ai, com **a mesma conta do aplicativo** (02 §3). O menu já mudou de lugar; confirmar em H1.

### 6.3 Ligar uma luz
```
Dedo → tela "Ligando…" → POST .../shadow/properties/issue → "success": true (só aceito)
     → WebSocket: devicePropertyChange, valor true → tela "Ligada"
     (sem evento em 2 s: GET detail → "Ligada" ou volta e avisa)
```

### 6.4 Toque com foto
```
0,0 s  evento chega → tela acende, som, "Alguém tocou", "Buscando foto…"
0,1 s  POST capture/allocate → ACCEPTED
2,1 s  POST capture/resolve  → NOT_READY → repetir a cada 2 s
~4–8 s [E] decrypt_image_url preenchida → baixar → abrir → foto na tela
```
A foto é tirada **depois** do toque. A pessoa pode já ter saído do quadro. Isso não é defeito do painel.

### 6.5 Toque sem foto
Igual até o passo 2. Depois, recusa ou até ~39 s sem imagem: o quadro da foto troca para o motivo (4.3). O título "Alguém tocou" e a hora continuam grandes. O som já tocou no segundo zero.

### 6.6 Dois painéis em sincronia
```
Painel 2 (dedo) ─intenção "definir"─▶ Principal ─POST─▶ Tuya
Painel 2 e Principal: "Ligando…"      Tuya ─WebSocket─▶ Principal ─estado─▶ Painel 2: "Ligada"
Campainha: Principal recebe → avisa todos → pede UMA foto → repassa o JPEG
```

### 6.7 Três painéis: a escolha

| | Cada um por si | **Principal + secundários (escolhido)** |
|---|---|---|
| Conexões com a Tuya | 3; limite desconhecido | 1 |
| Consumo da cota | ~3 vezes | 1 vez |
| Fotos por toque | 3 pedidos, gasta a bateria | 1 |
| Chave guardada em | 3 painéis | 1 (ou 2, com reserva) |
| Um painel desligado | Os outros seguem | Precisa de reserva |
| Trabalho | Quase nenhum | Protocolo na rede local |

**Escolha:** principal + secundários, no marco 5. **O primeiro painel nasce como `sozinho`** e já entrega tudo.

**Alternativa sem código novo:** colocar os três como `sozinho`. A sincronia vem da própria Tuya. Só um deles fica com `pede_foto` ligado; os outros mostram "Alguém tocou". Usar se a rede local der problema **e** o teste H11 mostrar que três conexões são aceitas.

**Se o principal desligar:**
- Principal manda sinal a cada 5 s. Após 30 s sem sinal, o secundário mostra "O painel principal está desligado", marca os estados como desatualizados e bloqueia os botões.
- **Com painel reserva** (opcional, escolhido pelo usuário): ele guarda uma cópia da chave e assume após esses 30 s. Quando o principal volta e completa a validação, a reserva se recolhe. Os demais seguem quem tiver a prioridade mais alta.
- Se a rede se partir e os dois se acharem principais, o pior caso é ter duas conexões e duas fotos por alguns instantes.
- **Sem reserva, a campainha não toca em lugar nenhum com o principal desligado.** A tela de "Outros painéis" diz isso e recomenda a reserva.

**Protocolo local:** mDNS `_casaesp._tcp`, sem nome da pessoa ou do painel no anúncio; WebSocket na rede de casa.
- **Parear:** o principal mostra um código de 16 letras e números (80 bits), válido por 10 min. O usuário o digita no portal do secundário. Dentro da conversa cifrada, o principal entrega uma chave própria daquele painel e descarta o código.
- **Cifra:** AES-256-GCM em cada mensagem, com chave de sessão derivada (HKDF) da chave do par e de números aleatórios dos dois lados. Contador por direção; mensagem repetida é recusada.
- **Mensagens:** `ola`, `estado` (comodos, aparelhos, campainha, avisos), `intencao`, `toque`, `silenciar`, `foto_inicio`, `foto_parte` (até 4 KB), `foto_fim`, `pulso`, `aviso_externo`.
- O secundário aceita `estado` só do seu principal. O principal aceita do secundário só intenções; `apagar_configuracao`, `abrir_portal`, `configurar_painel`, `definir_reserva`, `remover_painel` e `modo_diagnostico` nunca passam pela rede.
- `aviso_externo` só informa "tocaram". É a porta para o painel TuyaOpen ou, em último caso, o Xiaomi escondido como ajudante.

---

## 7. Erros, segurança e memória

### 7.1 Leitura das respostas
- **Olhar `success`, não só o HTTP**: erro vem com HTTP 200 (02 §6.2).
- **`code` pode ser número ou texto.** Guardar como texto.
- `result: null` com `success: true` = aparelho não existe: tirar da lista após novo `devices/all`.
- `model` é texto JSON dentro de JSON; `properties`, `capture_json` e `resolve_json` também. Gerar com a biblioteca, nunca juntando textos.
- `data.status` é lista em `devicePropertyChange` e texto em `onlineStatusChange`.
- Evento ou campo desconhecido: contar e ignorar. Resposta cortada ou inválida: erro, nunca estado.
- Mensagem do WebSocket maior que 64 KB **[S]**: descartar e contar. Juntar as que vierem em pedaços.

### 7.2 Segurança

| Item | Decisão |
|---|---|
| Entrada da chave | Só pelo portal. Nunca no código, no Git, no simulador ou num arquivo de exemplo |
| Portal | Só na rede própria do painel, com WPA2 e senha aleatória nova a cada abertura. Fecha em 10 min. Só abre na primeira vez ou por Ajustes, com o dedo na tela. **Não existe na rede da casa** |
| Página do portal | Cada envio exige um código anti-falsificação. O campo da chave sai sempre vazio; mostra só "chave salva, região AZ" |
| TLS | Pacote de certificados do ESP-IDF, nome do servidor conferido e validade ligada (`CONFIG_MBEDTLS_HAVE_TIME_DATE=y`). **Nenhuma opção para desligar.** Se o domínio da foto falhar na conferência, não há foto, e o diagnóstico diz por quê |
| Redirecionamento | Não seguir nos pedidos com chave. Na foto, no máximo 2 e só `https` |
| Registros | O redator apaga qualquer `sk-…`, `Authorization`, senha, `encryption_key`, o que vem após `?` em endereços e encurta IDs. Nível `INFO` no uso normal. Registro HTTP detalhado do ESP-IDF proibido |
| Evento desconhecido da campainha | Registra código, tipo e tamanho. O valor só aparece no **modo diagnóstico** por USB, ligado na tela por 10 min, porque pode conter links de fotos |
| Despejo de falhas (core dump) | Não gravar na flash: poderia conter a chave |
| Consentimento | Guardado com data; dá para retirar em Ajustes |

**Guardar a chave: três níveis**

| Nível | Protege de | Custo |
|---|---|---|
| 0. NVS simples | Nada: o cabo USB lê tudo | Nenhum |
| **1. NVS cifrada, chave no chip (HMAC)** | Quem copia a flash | Gasta um bloco de eFuse, **para sempre**; a placa continua regravável |
| 2. Criptografia de flash + *secure boot* | Também quem grava outro programa no painel | Irreversível; erro pode inutilizar a placa |

**Decisão:** nível 0 nos testes de bancada, com chave que você possa cancelar; **nível 1 antes de pendurar na parede**; nível 2 não recomendado para este projeto. No nível 1, alguém habilidoso ainda pode gravar um programa próprio e pedir ao chip que decifre. Ele atrasa, não impede.

**Se roubarem um painel**

| Painel | O ladrão pode obter | O que fazer |
|---|---|---|
| `sozinho`, principal ou reserva | Senha do Wi-Fi e chave: **controle dos aparelhos e pedido de fotos da sua porta** | Cancelar a chave em tuya.ai, trocar a senha do Wi-Fi |
| Secundário comum | Senha do Wi-Fi e acesso àquele painel, enquanto estiver na sua rede | "Remover painel" no principal, trocar a senha do Wi-Fi |

**A confirmar em H1, antes de gravar:** se dá para cancelar a chave. Não há documentação disso (02 §3).

**Zona cinzenta:** a Tuya diz que o WebSocket deve rodar em servidor (02 §3). O painel mantém a chave fora de navegador e celular, que é o motivo dado, mas não há autorização explícita.

### 7.3 Memória

ESP32-S3 com 512 KB internos e 8 MB de PSRAM (R8 **[S]**; conferir em H0).

| Uso | Interna | PSRAM | Origem |
|---|---|---|---|
| Dados fixos do programa de prova | 90 KB | — | [MEDIDO], inclui 64 KB padrão da LVGL, que irão para a PSRAM |
| Código em RAM interna e cache | ~120 KB | — | [E] |
| Wi-Fi e rede | ~60–80 KB | — | [E] |
| Pilhas das tarefas | ~45 KB | — | [E]: app 12, http 2×10, ws 8, som 4 |
| Quadro 480×320×2 | — | 300 KB | Conta exata |
| Faixas para girar e enviar | 2×25,6 KB | — | 320×40×2 cada |
| Memória da LVGL | — | 256 KB | [E] |
| TLS: até 3 conexões | ~10 KB cada | ~40 KB cada | [E]; `CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC=y` |
| JSON e aparelhos | — | ~200 KB | [E], 30 aparelhos |
| JPEG recebido | — | até 512 KB | Limite nosso |
| Foto aberta | — | 614 KB | 640×480×2 |
| Histórico | — | até 1,5 MB | Limite nosso |
| **Total** | **~390 KB [E]** | **~3,5 MB [E]** | |

A RAM interna é o aperto; a PSRAM sobra. **Regra de parada (H4):** com WebSocket, comando e foto ao mesmo tempo, manter **≥ 40 KB internos livres** e um bloco contíguo de ≥ 16 KB. Abaixo disso, reduzir as faixas de envio, unir as tarefas HTTP e usar buffers TLS dinâmicos, nesta ordem.

**Foto:** só JPEG *baseline*. Até 1600×1200 **[S]**: acima disso, `formato_nao_suportado`. Reduzir ao abrir, em múltiplos de 8. O simulador usa o decodificador da LVGL, com a mesma restrição.

**Tela:** o driver em QSPI **exige enviar o quadro inteiro, de cima para baixo**; não aceita só o pedaço que mudou. O painel é 320×480 "em pé", então usamos LVGL em modo `FULL`, giramos por faixas e enviamos. Só desenhar quando algo mudar. A 40 MHz, a conta dá ≥ 15 ms por quadro só de envio; esperar 15 a 30 quadros por segundo **[E]**.

**Partições (16 MB):** `nvs` 64 KB, `otadata` 8 KB, `phy_init` 4 KB, `app0` e `app1` 4 MB cada, `dados` com o resto. A atualização é por USB; o segundo espaço fica reservado.

**`sdkconfig.defaults` obrigatório:** flash 16 MB, PSRAM octal 80 MHz, CPU 240 MHz, `MBEDTLS_EXTERNAL_MEM_ALLOC`, `MBEDTLS_HAVE_TIME_DATE`, pacote de certificados, partições próprias, core dump desligado.

---

## 8. Critérios de aceitação

### 8.1 No simulador (usuário-testador)

Usar o dedo (`casa_dedo`) nos alvos. Tempos são do relógio simulado.

**Início e aparelhos**
- **T1.** Casa `padrao`: o Início mostra 3 cômodos com a contagem certa de ligados em até 15 s.
- **T2.** Antes da primeira leitura, os estados são "—", nunca "Desligada".
- **T3.** Casa `vazia`: aparece a mensagem de conta sem aparelhos.
- **T4.** Casa `grande`: rolar mostra os 6 cômodos e os 30 aparelhos; acentos corretos; nenhum texto vaza do cartão.
- **T5.** Casa `estranha`: nada trava; aparelho sem liga/desliga mostra "Sem controle disponível".
- **T6.** Trocar os nomes da casa falsa muda a tela inteira: nenhum aparelho está fixo no código.

**Comandos**
- **T7.** Tocar na luz: "Ligando…" em até 100 ms e "Ligada" só após a confirmação.
- **T8.** `aceita_mas_nao_executa`: em até 8 s volta ao estado anterior e avisa "Não consegui confirmar". "Ligada" não aparece em nenhum quadro.
- **T9.** `erro`: volta e avisa "Não deu certo".
- **T10.** `executa_sem_responder`: termina em "Ligada", descoberta pelo `detail`.
- **T11.** Cinco toques rápidos: no máximo um envio por vez e o final é igual ao último toque.
- **T12.** Intensidade: arrastar gera **um** envio, ao soltar, dentro de `min`/`max`.
- **T13.** Interruptor de duas teclas: cada tecla funciona sozinha.
- **T14.** `mudou_fora`: a tela muda sem ninguém tocar nela.
- **T15.** Aparelho offline: "Sem sinal" e nenhum envio.
- **T16.** "Apagar tudo": pede confirmação, respeita as exceções e, com um aparelho falhando, informa "x de y".

**Conexão**
- **T17.** Sem internet: aviso em até 40 s, estados marcados "Pode ter mudado", botões recusam com explicação. Ao voltar, tudo se atualiza sozinho.
- **T18.** WebSocket cai com 1006: reconecta com espera crescente e relê os estados.
- **T19.** Chave inválida: tela E8, com duas chamadas no máximo antes dela e nenhuma insistência depois.
- **T20.** `recusar_1008` com REST ok: **não** diz que a chave venceu; mostra "Sem avisos ao vivo" e as luzes seguem funcionando.
- **T21.** `regiao_desconhecida`: mensagem própria e nenhum pedido enviado.
- **T22.** Limite com `Retry-After` 30: nenhum pedido por 30 s, contagem visível, comando recusado na hora.
- **T23.** 24 h simuladas sem uso: menos de 100 pedidos.

**Campainha**
- **T24.** Tocar com a tela em repouso: acende, toca o som e mostra "Alguém tocou" em até 300 ms após o evento, sem esperar foto.
- **T25.** Foto pronta em 5 s, com `ACCEPTED` e depois com `READY`: aparece nos dois casos, inteira e sem distorção.
- **T26.** `url_vazia`, `nunca`, `recusada`, `erro_baixar`, `progressivo`: cada um mostra o texto certo, "Alguém tocou" continua, nada fica girando para sempre (limite de 60 s).
- **T27.** `nunca`: contar os pedidos: 1 `allocate` e no máximo 18 `resolve`.
- **T28.** Foto não permitida: nenhum pedido de captura.
- **T29.** Regra `direto` e regra `espelho`: mesma experiência, só mudando a configuração.
- **T30.** Dois avisos em 5 s contam um toque; com 25 s de intervalo, dois.
- **T31.** "Silenciar" para o som e mantém a tela; "Fechar" volta para onde a pessoa estava.
- **T32.** Aprender: três toques levam ao candidato certo; com `nao_chega`, mostra "Nenhum aviso chegou".
- **T33.** Luz mudando de estado nunca dispara a campainha.
- **T34.** Horário silencioso: acende sem som.
- **T35.** "Últimos toques" guarda 5, com hora e foto ou "Sem foto".

**Dois painéis**
- **T36.** Ligar no painel 2 muda os dois em até 2 s.
- **T37.** Um toque aparece nos dois com **um** `allocate`. A mesma foto chega aos dois.
- **T38.** "Silenciar" em um silencia os dois.
- **T39.** Principal desligado: em até 35 s o outro avisa e bloqueia. Com reserva, ela assume e a luz volta a funcionar. Quando o principal retorna, sobra um só conectado.
- **T40.** Dois painéis `sozinho`: sincronizam pela nuvem falsa e só um pede foto.
- **T41.** Mensagem local repetida ou alterada é recusada.

**Tela e segurança**
- **T42.** Todo alvo ≥ 56×56, principais ≥ 64×64, sem sobreposição, dentro da tela (lido de `casa_tela()`).
- **T43.** Em repouso, o primeiro toque só acorda.
- **T44.** Todas as telas e estados da 4.3 são alcançáveis e estão em português, sem texto cortado.
- **T45.** Com uma chave de mentira marcada, ela não aparece em `casa_estado()`, nos registros nem nas mensagens entre painéis (só cifrada, no caso da reserva).
- **T46.** A página do simulador não faz nenhum pedido de rede.
- **T47.** Hora desconhecida: "--:--", e a campainha ainda funciona.
- **T48.** Primeira configuração (`configurado: false`): cada resultado do portal mostra o texto certo; com `ok`, chega ao Início.

### 8.2 Só com o aparelho

- **H0.** Placa identificada: modelo, PSRAM, flash, pinos.
- **H1.** Chave obtida, região lida, validade e cancelamento conferidos na página da chave.
- **H2.** `devices/all`, `model`, `detail` e as rotas de cômodos respondem. Formatos guardados sem IDs.
- **H3.** Luz e tomada reais ligam e confirmam. Medir o tempo; meta de 2 s em 9 de 10 vezes.
- **H4.** Memória dentro da regra da 7.3, após 24 h ligado e 100 comandos.
- **H5.** Toque chega pelo WebSocket: 10 toques, contar quantos e o atraso.
- **H6.** Toque chega pelo espelho: 10 toques, idem; o espelho desliga sozinho entre eles.
- **H7.** Foto com a campainha recém-acordada: 10 tentativas.
- **H8.** Foto após 10 min parada: 10 tentativas. Tamanho, dimensões, *baseline* ou não, domínio e certificado.
- **H9.** "Alguém tocou" legível a 2 m; som audível no cômodo vizinho.
- **H10.** Dedo acerta os alvos nas quatro bordas; imagem não rasga nem sai espelhada.
- **H11.** Duas e depois três conexões WebSocket com a mesma chave por 1 h.
- **H12.** Roteador reiniciado e internet cortada: volta sozinho.
- **H13.** Três painéis reais: T36 a T39.
- **H14.** Leitura da flash por USB não revela a chave (nível 1).

---

## 9. Quando os aparelhos chegarem

Fazer nesta ordem. Os passos 1 a 5 **não precisam do painel**.

| # | Fazer | Se der certo | Se não der |
|---|---|---|---|
| 1 | Parear a campainha no aplicativo e tocar | Seguir | Trocar a campainha enquanto há garantia |
| 2 | Conferir se luzes e tomadas estão **no mesmo aplicativo** | Seguir | Fora da Tuya não entram nesta versão |
| 3 | No app: Automação → mudança de aparelho → campainha. **Fotografar todas as condições** | Há "tocou" → preparar o espelho (passo 6) | Espelho descartado; depende do passo 5 |
| 4 | Obter a chave em tuya.ai. Olhar validade e como cancelar. Num computador, listar aparelhos com os scripts oficiais (H1, H2) | Marco 2 liberado | Chave recusada: conferir a conta. Lista vazia: provável conta ou região errada |
| 5 | Deixar o WebSocket ouvindo e tocar 10 vezes; ficar 5 min sem tocar; passar na frente sem tocar (H5) | ≥ 9 de 10, sem alarme falso → **fonte A** | Seguir para o 6 |
| 6 | Criar "tocou → liga interruptor virtual → espera → desliga". Ver se ele aparece em `devices/all` e tocar 10 vezes (H6) | ≥ 9 de 10 → **fonte B** | Virtual não aparece: repetir com uma tomada que já tenha. Se falhar também, decidir pela **fonte C** (outro firmware) ou, por último, o Xiaomi escondido |
| 7 | Pedir foto logo após tocar e depois de 10 min parada (H7, H8) | Ligar `FotoCapturaIpc` | Só acordada funciona: manter, pois o toque a acorda. Nunca funciona: `SemFoto` |
| 8 | Painel: ligar no USB, ler chip, flash e PSRAM; comparar a etiqueta com a tabela de pinos (H0) | Gravar o teste de tela | Pinos diferentes: mudar só `placa.h`. PSRAM ausente: parar e revisar |
| 9 | Tela, toque, som, nessa ordem (H10) | Gravar o firmware | Imagem errada: testar a sequência de inicialização do fabricante |
| 10 | Luz real pelo painel, memória, 24 h ligado (H3, H4) | Marco 2 concluído | Memória baixa: medidas da 7.3 |
| 11 | Campainha completa no painel | Marco 4 concluído | Voltar ao passo que falhou |
| 12 | Ligar a criptografia nível 1 e pendurar (H14) | Comprar ou montar os outros | — |
| 13 | Com 2 ou 3 painéis: H11 e H13 | Papel definitivo | Limite de conexões baixo: principal + secundários obrigatório |

**Antes de gravar pela primeira vez:** salvar uma cópia da flash original com o `esptool`, para poder voltar.

**Pinos [S], da placa irmã JC3248W535** ([repositório](https://github.com/NorthernMan54/JC3248W535EN)). O anúncio diz JC4832W535; **não gravar antes de conferir**:

| Função | GPIO |
|---|---|
| Tela QSPI CS / CLK | 45 / 47 |
| Tela D0–D3 | 21, 48, 40, 39 |
| Tela TE | 38 |
| Luz de fundo | 1 |
| Toque I2C SDA / SCL | 4 / 8 |
| Amplificador I2S LRCLK / BCLK / DATA | 2 / 42 / 41 |
| microSD CS / CLK / MOSI / MISO | 10 / 12 / 11 / 13 |
| Tensão da bateria | 5 |

**O alto-falante pode não vir na caixa.** A placa irmã tem amplificador; o falante em si precisa ser conferido. Sem ele, o aviso é só visual: piscar a tela no toque, até resolver.

---

## 10. Marcos e o que fica de fora

| Marco | Entrega | Precisa de hardware? | Pronto quando |
|---|---|---|---|
| **M1** | Núcleo, casa falsa, telas, simulador com 1 painel | Não | T1–T35 e T42–T48, mais testes no computador |
| **M2** | Firmware compila; portas do ESP, portal, cofre | Compila sem; valida com | `pio run` sem erro; depois H0–H4, H10, H12 |
| **M3** | Dados reais: formatos de `model` e cômodos viram testes | Só a conta | H1, H2 |
| **M4** | Campainha real | Sim | H5–H9 |
| **M5** | Principal, secundário e reserva | Simulador primeiro | T36–T41; depois H11, H13 |
| **M6** | Ar-condicionado | Só com AC Tuya | `enum` e `value` do `model` real viram tela |

O contrato (seção 5) já prevê M5. O front-end pode desenhar tudo de uma vez.

**Ar-condicionado:** aparelhos com controles `opcao` e `faixa` já cabem no modelo. Se o seu for por controle remoto comum, vai exigir um emissor infravermelho Tuya, ou seja, compra futura.

**Quem faz o quê**
- **Código:** `nucleo/`, `src/`, `teste/`, `ponte_wasm.cpp`, `nuvem_falsa`.
- **Validação:** testes, `pio run`, revisão das regras 7.1 e 7.2.
- **Front-end:** `ui/`, `pagina.html`, fontes. Só lê `EstadoUi` e envia `Intencao`.
- **Testador:** 8.1, no `publicado/index.html`.

**Fora desta versão**
- Vídeo ao vivo, gravação de vídeo, conversar com o visitante, abrir portão.
- Aviso de movimento. Só toque.
- Controle local sem internet: **sem internet, os botões não funcionam**.
- TuyaOpen junto do cliente `sk-`; cliente Pulsar; API clássica; Home Assistant.
- Cor das lâmpadas, cenas, horários e gráficos. Continuam no aplicativo.
- Acesso de fora de casa e atualização pela internet.
- Aparelhos que não são Tuya.

### Suposições a derrubar primeiro
1. Luzes e tomadas são Tuya e aparecem na conta da chave.
2. A placa é igual à JC3248W535 e tem 8 MB de PSRAM.
3. A cota aguenta uso normal de uma casa.
4. A chave dura meses, não dias. Se durar pouco, o sistema funciona, mas incomoda.
5. O toque chega por A ou B.
6. Existe alto-falante, ou dá para ligar um que você já tenha.
