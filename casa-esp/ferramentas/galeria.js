// Fotografa todas as telas e estados no simulador de verdade (o mesmo código da placa).
// Uso: node ferramentas/galeria.js <pasta>; depois ferramentas/folhas.py <pasta> <saída>
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const R = path.join(__dirname, '..'), { Casa } = require(R + '/simulador/src/casa.js');
const motor = require(process.env.CASA_MOTOR || R + '/build/wasm/casa_motor.js'), D = process.argv[2];
fs.mkdirSync(D, { recursive: true });
const lista = [];
function png(q) {
  const W = 480, H = 320, r = Buffer.alloc(H * (W * 3 + 1));
  for (let y = 0, i = 0, k = 0; y < H; y++) { i++; for (let x = 0; x < W; x++) { const v = q[k++]; r[i++] = (v >> 11) * 255 / 31; r[i++] = ((v >> 5) & 63) * 255 / 63; r[i++] = (v & 31) * 255 / 31; } }
  const ch = (t, d) => { const b = Buffer.alloc(12 + d.length); b.writeUInt32BE(d.length); b.write(t, 4); d.copy(b, 8); b.writeUInt32BE(zlib.crc32(b.subarray(4, 8 + d.length)), 8 + d.length); return b; };
  const h = Buffer.alloc(13); h.writeUInt32BE(W); h.writeUInt32BE(H, 4); h[8] = 8; h[9] = 2;
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), ch('IHDR', h), ch('IDAT', zlib.deflateSync(r)), ch('IEND', Buffer.alloc(0))]);
}
class Mao {
  static async criar(op = [{ painel: 'p1' }], ms = 40000) { const m = new Mao(); m.c = await Casa.criar(op, motor); m.i = 0; m.av(ms).vivo(); return m; }
  get p() { return this.c.p[this.i]; } get tela() { return this.p.tela(); }
  av(ms) { this.c.avancar(ms); return this; }
  vivo() { this.c.toque(this.i, 240, 2); this.c.assentar(this.i); return this; }  // só para não descansar
  cen(o) { if (!this.p.cenario(o)) throw Error('cenário ' + JSON.stringify(o)); return this.av(60); }
  int(o) { this.p.intencao(o); return this.av(60); }
  alvo(id) { return this.tela.alvos.find((a) => a.id === id); }
  bater(id) { const a = this.alvo(id); if (!a) throw Error('sem ' + id + ' em ' + this.tela.tela + ': ' + this.tela.alvos.map((q) => q.id)); this.c.toque(this.i, a.x + (a.l >> 1), a.y + (a.a >> 1)); return this; }
  achar(id) { for (let k = 0; k < 40 && (!this.alvo(id) || this.alvo(id).parcial); k++) { this.c.arrastar(this.i, [300, 225], [300, 105]); this.c.assentar(this.i); } return this; }
  tocar(...ids) { for (const id of ids) { this.achar(id).bater(id); this.c.assentar(this.i); } return this; }
  rolar(n = 1) { while (n--) { this.c.arrastar(this.i, [300, 235], [300, 75]); this.c.assentar(this.i); } return this; }
  lado() { this.c.arrastar(this.i, [420, 130], [120, 130]); this.c.assentar(this.i); return this; }
  foto(folha, legenda) {
    const t = this.tela, ruim = t.textos.filter((x) => x.reticencias && !x.parcial).map((x) => x.t);
    if (ruim.length) console.log('CORTADO', legenda, ruim);
    const n = String(lista.length).padStart(3, '0') + '.png';
    fs.writeFileSync(path.join(D, n), png(this.p.quadro())); lista.push({ folha, legenda, arquivo: n }); return this;
  }
}
const L1 = 'aparelho/tuya:falso-luz-1/switch_led', L2 = 'aparelho/tuya:falso-luz-2/switch_led', FITA = 'aparelho/tuya:falso-fita/switch_led';
const cidade = (m) => m.int({ tipo: 'buscar_cidade', nome: 'Cidade Falsa' }).av(1500);
const comClima = (m) => cidade(m).tocar('cidade/0').av(1500).tocar('voltar');
const sensores = (m) => { m.cen({ tipo: 'casa', nome: 'sensores' }).av(45000).vivo(); return m.int({ tipo: 'definir_sensor', comodo_id: 'c1', aparelho_id: 'tuya:falso-termometro' }); };
const partes = {
  async uso() {
    const F = '01-dia-a-dia', m = await Mao.criar(); comClima(sensores(m)).av(300);
    m.foto(F, 'Casa'); m.tocar('comodo/c1').foto(F, 'Cômodo, com temperatura e cenas').lado().foto(F, 'Cômodo, segunda página');
    m.tocar(FITA + '/detalhes').foto(F, 'Luz no modo cor'); m.tocar('cor/colour_data/branco').av(6000).vivo().foto(F, 'Luz no branco');
    m.tocar('voltar', 'voltar', 'deck/painel'); const l = m.tela.alvos.find((a) => /Escolher/.test(a.texto)); m.tocar(l.id, 'bloco_aparelho/tuya:falso-luz-1/switch_led');
    m.cen({ tipo: 'foto', comportamento: 'pronta_apos_ms', ms: 3000 }).cen({ tipo: 'tocar', via: 'direto' }).av(9000).tocar('fechar').foto(F, 'Painel, com clima e previsão');
    m.cen({ tipo: 'tocar', via: 'direto' }).av(9000).foto(F, 'Alguém na porta'); m.av(200000).foto(F, 'Repouso, com visita não vista');
  },
  async luz() {
    const F = '02-luz-e-cenas', m = await Mao.criar(); sensores(m); m.tocar('comodo/c1');
    m.bater('cena/cinema').av(900).foto(F, 'Cena sendo aplicada').av(12000).vivo().foto(F, 'Cena Cinema aplicada');
    m.cen({ tipo: 'comando', comportamento: 'erro', aparelho_id: 'falso-luz-2' }).tocar('cena/claro').av(6000).foto(F, 'Cena com uma falha'); m.cen({ tipo: 'comando', comportamento: 'normal' }).av(12000).vivo();
    m.tocar(L1 + '/detalhes').foto(F, 'Luz só com brilho'); const a = m.alvo('faixa/bright_value'); m.p.dedo(a.x + 40, a.y + 150, true); m.av(60); m.p.dedo(a.x + 40, a.y + 90, true); m.av(60).foto(F, 'Brilho sob o dedo'); m.p.dedo(a.x + 40, a.y + 90, false); m.av(300).foto(F, 'Brilho sendo enviado').av(5000);
    m.tocar('controle/switch_led').av(5000).foto(F, 'Luz apagada'); m.tocar('voltar').lado().tocar(FITA + '/detalhes', 'mais').foto(F, 'Outros controles da luz');
  },
  async estados() {
    const F = '03-aparelhos', m = await Mao.criar(); m.tocar('comodo/c1').bater(L2).av(350).foto(F, 'Ligando').av(4000).foto(F, 'Ligou');
    m.cen({ tipo: 'comando', comportamento: 'erro' }).tocar(L2).av(3000).foto(F, 'Não deu certo'); m.av(7000).cen({ tipo: 'comando', comportamento: 'aceita_mas_nao_executa' }).tocar(L2).av(9000).foto(F, 'Aceito, mas sem confirmação');
    m.cen({ tipo: 'aparelho', aparelho_id: 'falso-luz-2', online: false }).av(6000).vivo().foto(F, 'Um aparelho sem sinal'); m.tocar(L2 + '/detalhes').foto(F, 'Luz sem sinal');
    const n = await Mao.criar(); n.tocar('comodo/c2').foto(F, 'Cômodo sem lâmpada'); sensores(n); n.tocar('voltar', 'comodo/c1').lado(); if (!n.alvo('aparelho/tuya:falso-termometro')) n.lado(); n.tocar('aparelho/tuya:falso-termometro').foto(F, 'Sensor');
  },
  async casas() {
    const F = '04-casa-e-painel'; let m = await Mao.criar(); m.foto(F, 'Casa sem clima'); m.tocar('deck/painel').foto(F, 'Painel sem clima: relógio').tocar('deck/casa', 'apagar_tudo').foto(F, 'Confirmar Apagar tudo'); m.tocar('dialogo_sim').av(300).foto(F, 'Apagando');
    m.av(12000).vivo().foto(F, 'Tudo apagado');
    m = await Mao.criar(); m.cen({ tipo: 'casa', nome: 'grande' }).av(35000).vivo().foto(F, 'Casa grande, em páginas');
    m = await Mao.criar(); m.cen({ tipo: 'casa', nome: 'estranha' }).av(45000).vivo().foto(F, 'Casa com um aparelho sem sinal').tocar('comodo/c1').lado().foto(F, 'Aparelho sem controle e aparelho sem sinal');
  },
  async semComodo() {
    const F = '05-vazios-e-noite'; let m = await Mao.criar(); for (const c of ['c1', 'c2', 'c3']) m.int({ tipo: 'apagar_comodo', comodo_id: c }); m.av(500).foto(F, 'Sem cômodos: convite para criar');
    m.tocar('criar_comodo').foto(F, 'Escolher o nome do cômodo').tocar('nome/Sala').av(500); const s = m.tela.alvos.find((a) => a.texto.startsWith('Sala')); m.tocar(s.id).foto(F, 'Cômodo novo, vazio').tocar('por_aparelhos').foto(F, 'Pôr aparelhos no cômodo');
    m = await Mao.criar(); m.cen({ tipo: 'casa', nome: 'vazia' }).av(30000).vivo().foto(F, 'Conta sem aparelhos').tocar('campainha').foto(F, 'Porta, sem nenhum toque');
    m = await Mao.criar(); m.cen({ tipo: 'hora', epoch_ms: Date.UTC(2026, 11, 27, 0, 30) }).av(20000).vivo();
    m.foto(F, 'Casa à noite: aceso mais escuro').tocar('comodo/c1').foto(F, 'Cômodo à noite');
  },
  async porta() {
    const F = '06-campainha', m = await Mao.criar(); m.cen({ tipo: 'foto', comportamento: 'pronta_apos_ms', ms: 4000 }).cen({ tipo: 'tocar', via: 'direto' }).av(1500).foto(F, 'Tocou, buscando a foto').av(9000).foto(F, 'Foto pronta').tocar('silenciar').foto(F, 'Silenciada').tocar('fechar');
    m.cen({ tipo: 'foto', comportamento: 'recusada' }).cen({ tipo: 'tocar', via: 'direto' }).av(20000).foto(F, 'Sem foto, com o motivo').av(150000).vivo().foto(F, 'Casa, com visita não vista'); m.tocar('campainha').foto(F, 'Porta: últimos toques');
    const ts = m.tela.alvos.filter((a) => a.id.startsWith('toque/')); m.tocar(ts.pop().id).foto(F, 'Foto de um toque').tocar('voltar', ts[0].id).foto(F, 'Toque sem foto');
  },
  async rede() {
    const F = '07-conexao'; let m = await Mao.criar(); m.cen({ tipo: 'rede', internet: false }).av(40000).vivo().foto(F, 'Sem internet').tocar('comodo/c1').foto(F, 'Cômodo sem internet').tocar('voltar', 'deck/painel').foto(F, 'Painel sem internet').av(70000).foto(F, 'Repouso sem internet');
    m = await Mao.criar(); m.cen({ tipo: 'chave', situacao: 'invalida' }).av(20000).foto(F, 'Chave vencida ou cancelada').tocar('agora_nao').foto(F, 'Chave vencida, depois de "Agora não"');
    m = await Mao.criar(); m.cen({ tipo: 'ws', acao: 'recusar_1008' }).av(35000).vivo().foto(F, 'Sem avisos ao vivo');
    m = await Mao.criar([{ painel: 'p1' }], 60); m.foto(F, 'Ligando');
  },
  async portal() {
    const F = '08-primeira-vez', m = await Mao.criar([{ painel: 'p1', configurado: false }], 1500); m.tocar('fechar_portal').foto(F, 'Boas-vindas').tocar('abrir_portal'); m.foto(F, 'Entrar na rede do painel');
    m.cen({ tipo: 'portal_enviar', resultado: 'chave_recusada' }).av(300).foto(F, 'Testando').av(15000).foto(F, 'Chave recusada'); m.cen({ tipo: 'portal_enviar', resultado: 'senha_wifi_errada' }).av(15000).foto(F, 'Senha do Wi-Fi errada');
    m.cen({ tipo: 'portal_enviar', resultado: 'ok', cidade: 'Cidade Falsa' }); for (let k = 0; k < 400 && !/Tudo certo/.test(JSON.stringify(m.tela.textos)); k++) m.av(100); m.av(400).foto(F, 'Tudo certo'); m.av(20000).foto(F, 'Escolher a cidade');
    const n = await Mao.criar(); n.tocar('ajustes', 'ajuste/wifi').foto(F, 'Trocar Wi-Fi ou chave');
  },
  async ajustes() {
    let F = '09-ajustes'; const m = await Mao.criar(); comClima(m); m.tocar('ajustes').foto(F, 'Ajustes').rolar(2).foto(F, 'Ajustes, continuação'); m.tocar('deck/casa', 'ajustes', 'ajuste/painel').foto(F, 'Este painel').rolar(2).foto(F, 'Este painel, continuação').rolar(4).foto(F, 'Este painel, fim');
    m.tocar('apagar_config').foto(F, 'Confirmar Restaurar'); m.tocar('dialogo_nao', 'voltar', 'deck/casa', 'ajustes', 'ajuste/casa').foto(F, 'Aparelhos e cômodos'); m.tocar('organizar/tuya:falso-luz-1').foto(F, 'Organizar um aparelho');
    F = '10-ajustes'; m.rolar(2).foto(F, 'Organizar, continuação'); m.tocar('voltar'); for (let k = 0; k < 6; k++) { m.c.arrastar(0, [300, 100], [300, 260]); m.c.assentar(); } m.tocar('comodo_cfg/c1').foto(F, 'Ajustes do cômodo');
    m.tocar('voltar', 'voltar', 'deck/casa', 'ajustes', 'ajuste/campainha').foto(F, 'Campainha').tocar('escolher').foto(F, 'Qual é a campainha'); m.tocar('voltar', 'aprender').av(300).foto(F, 'Ensinar o toque: silêncio'); for (let k = 0; k < 300 && !/Aperte/.test(JSON.stringify(m.tela.textos)); k++) m.av(100); m.foto(F, 'Ensinar o toque: apertar');
    m.tocar('aprender_cancelar', 'foto'); if (!m.tela.dialogo) m.tocar('foto'); m.foto(F, 'Permitir fotos').tocar('dialogo_nao', 'voltar', 'ajuste/clima').foto(F, 'Clima');
    F = '11-ajustes'; m.tocar('voltar', 'deck/casa', 'ajustes', 'ajuste/decks').foto(F, 'O que aparece no Painel'); m.tocar(m.tela.alvos.find((a) => a.id.startsWith('bloco_cfg/')).id).foto(F, 'Escolher o aparelho do Painel').tocar('voltar', 'voltar', 'deck/casa', 'ajustes', 'ajuste/diagnostico').foto(F, 'Diagnóstico');
    m.tocar('voltar', 'deck/casa', 'ajustes', 'ajuste/outros').foto(F, 'Outros painéis').tocar('codigo').foto(F, 'Código para outro painel');
    const d = await Mao.criar([{ painel: 'p1', papel: 'principal' }, { painel: 'p2', papel: 'secundario' }]); d.tocar('ajustes', 'ajuste/outros').foto(F, 'Painéis ligados a este'); d.i = 1; d.vivo().tocar('ajustes', 'ajuste/outros').foto(F, 'No segundo painel');
    const g = await Mao.criar(); cidade(g).foto(F, 'Cidades encontradas');
  },
};
(async () => {
  const so = process.argv.slice(3);
  for (const [n, f] of Object.entries(partes)) if (!so.length || so.includes(n)) try { await f(); } catch (e) { console.log('FALHA', n, e.message.slice(0, 400)); process.exitCode = 1; }
  fs.writeFileSync(path.join(D, 'lista.json'), JSON.stringify(lista)); console.log(lista.length + ' telas');
})();
