// Aceitação pela tela: clica com o dedo nos alvos e lê o que está escrito.
// O núcleo (T1–T41, T45, T47, T48) é provado em firmware/teste; aqui é a interface.
// node --test simulador/teste/aceitacao.test.js   (depois de compilar o simulador)
const test = require('node:test');
const assert = require('node:assert/strict');
const path = require('node:path');
const { Casa } = require('../src/casa.js');
const motor = require(process.env.CASA_MOTOR || path.join(__dirname, '../../build/wasm/casa_motor.js'));

const criar = async (op = [{ painel: 'p1' }], ms = 20000) => { const c = await Casa.criar(op, motor); c.avancar(ms); return new Mao(c); };
class Mao {
  constructor(c) { this.c = c; this.i = 0; }
  get tela() { return this.c.p[this.i].tela(); }
  get e() { return this.c.p[this.i].estado(); }
  get x() { return this.c.p[this.i].extra(); }
  get textos() { return this.tela.textos.map((t) => t.t); }
  tem(s) { return this.textos.some((t) => t.includes(s)); }
  avancar(ms, passo) { this.c.avancar(ms, passo); }
  cenario(o) { assert.ok(this.c.p[this.i].cenario(o), 'cenário recusado: ' + JSON.stringify(o)); this.c.avancar(40); }
  alvo(id) { return this.tela.alvos.find((a) => a.id === id); }
  tocar(id) {  // rola até achar, como uma pessoa
    let a = this.alvo(id);
    for (let k = 0; k < 40 && (!a || a.parcial); k++) {
      const antes = JSON.stringify(this.tela.alvos.map((q) => [q.id, q.y]));
      this.c.arrastar(this.i, [474, 250], [474, 130]); this.avancar(700);
      a = this.alvo(id);
      if (JSON.stringify(this.tela.alvos.map((q) => [q.id, q.y])) === antes) break;
    }
    assert.ok(a, `alvo ${id} não está em ${this.tela.tela}: ${this.tela.alvos.map((q) => q.id)}`);
    this.c.toque(this.i, a.x + (a.l >> 1), a.y + (a.a >> 1)); this.avancar(100);
  }
  ir(...ids) { for (const id of ids) this.tocar(id); }
}
const PERMITIDOS = /^[\n\x20-\x7E\u00A0-\u00FF\u2013\u2014\u2026]*$/;
function conferir(m, onde, cortaNome = false) {
  const t = m.tela;
  const vis = t.alvos;
  assert.ok(vis.length > 0 || t.tela === 'repouso' || t.tela === 'configurar', onde + ': tela sem saída');
  for (const a of vis) {
    assert.ok(a.x >= 0 && a.y >= 0 && a.x + a.l <= 480 && a.y + a.a <= 320, `${onde}: ${a.id} fora da tela`);
    if (a.parcial) continue;
    const min = a.principal ? 64 : 56;
    assert.ok(a.l >= min && (a.a >= min || a.id.startsWith('faixa/')), `${onde}: ${a.id} tem ${a.l}x${a.a}, mínimo ${min}`);
  }
  for (let i = 0; i < vis.length; i++) for (let j = i + 1; j < vis.length; j++) {
    const a = vis[i], b = vis[j];
    if (b.id === a.id + '/detalhes') continue;  // botão dentro do cartão, de propósito
    const sobre = a.x < b.x + b.l && b.x < a.x + a.l && a.y < b.y + b.a && b.y < a.y + a.a;
    assert.ok(!sobre, `${onde}: ${a.id} por cima de ${b.id}`);
  }
  for (const s of t.textos) {
    assert.match(s.t, PERMITIDOS, `${onde}: letra sem desenho em "${s.t}"`);
    assert.ok(s.fonte >= 18, `${onde}: letra pequena em "${s.t}"`);
    if (!cortaNome) assert.ok(!s.reticencias, `${onde}: texto cortado "${s.t}"`);
  }
}

test('T42 T44: telas alcançadas pelo dedo, tamanhos, sobreposição e textos inteiros', async () => {
  const m = await criar();
  const visitar = (onde) => conferir(m, onde);
  visitar('início');
  for (const s of ['Sala', 'Cozinha', 'Escritório']) assert.ok(m.tem(s));
  m.tocar('comodo/c1'); visitar('cômodo');
  m.tocar('aparelho/tuya:falso-luz-1/switch_led/detalhes'); assert.equal(m.tela.tela, 'aparelho'); assert.ok(m.tem('Intensidade')); visitar('aparelho');
  m.ir('voltar', 'voltar', 'deck'); assert.equal(m.tela.deck, 'painel'); visitar('deck');
  m.tocar('bloco/1-1'); assert.equal(m.tela.tela, 'escolher_bloco'); visitar('escolher bloco');
  m.tocar('bloco_aparelho/tuya:falso-luz-2/switch_led'); assert.ok(m.tem('Abajur')); visitar('deck com aparelho');
  m.tocar('bloco/1-1'); m.avancar(4000); assert.equal(m.e.aparelhos.find((a) => a.id === 'tuya:falso-luz-2').controles[0].confirmado, true);
  m.tocar('deck');
  m.tocar('campainha'); assert.ok(m.tem('Nenhum toque desde que o painel foi ligado.')); visitar('sem toques'); m.tocar('voltar');
  m.tocar('apagar_tudo'); assert.ok(m.tela.dialogo); assert.ok(m.tem('Desligar 5 aparelhos?')); visitar('diálogo'); m.tocar('dialogo_nao');
  m.tocar('ajustes'); visitar('ajustes');
  for (const [id, dentro] of [
    ['ajuste/casa', [['novo_comodo'], ['comodo_cfg/c1'], ['organizar/tuya:falso-luz-1']]],
    ['ajuste/campainha', [['escolher']]], ['ajuste/decks', [['bloco_cfg/painel/0-1'], ['bloco_cfg/painel/2-2']]], ['ajuste/clima', []],
    ['ajuste/painel', []], ['ajuste/outros', []], ['ajuste/diagnostico', []]]) {
    m.tocar(id); visitar(id);
    for (const [f] of dentro) { m.tocar(f); visitar(id + ' > ' + f); m.tocar('voltar'); }
    m.tocar('voltar'); assert.equal(m.tela.tela, 'ajustes', 'voltar de ' + id);
  }
  m.tocar('ajuste/outros'); m.tocar('codigo'); assert.ok(m.tem('Digite este código no outro painel:')); visitar('código');
});

test('T42 T44: campainha, foto, repouso, chave e configuração', async () => {
  const m = await criar();
  m.cenario({ tipo: 'foto', comportamento: 'pronta_apos_ms', ms: 4000 });
  m.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(200);
  assert.equal(m.tela.tela, 'campainha'); assert.ok(m.tem('Alguém tocou')); assert.ok(m.tem('Buscando foto')); conferir(m, 'tocou');
  assert.ok(m.x.sons >= 1);
  m.avancar(9000); assert.equal(m.e.campainha.toque.foto.estado, 'pronta'); conferir(m, 'com foto');
  m.tocar('silenciar'); conferir(m, 'silenciado'); m.tocar('fechar'); assert.equal(m.tela.tela, 'inicio');
  m.tocar('campainha'); conferir(m, 'toques'); m.tocar(m.tela.alvos.find((a) => a.id.startsWith('toque/')).id); assert.equal(m.tela.tela, 'foto'); conferir(m, 'foto guardada');
  const motivos = { nunca: 'A foto não chegou. A campainha pode estar dormindo.', recusada: 'A campainha recusou o pedido de foto.', erro_baixar: 'A foto chegou, mas não consegui abrir.', progressivo: 'A foto chegou, mas não consegui abrir.' };
  for (const [c, texto] of Object.entries(motivos)) {
    m.cenario({ tipo: 'foto', comportamento: c }); m.avancar(15000); m.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(58000);
    assert.ok(m.tem(texto), `${c}: ${m.textos}`); conferir(m, 'foto ' + c); m.tocar('fechar');
  }
  m.avancar(70000); assert.equal(m.tela.tela, 'repouso'); assert.match(m.textos[0], /^\d\d:\d\d$/); conferir(m, 'repouso');
  m.c.toque(0, 240, 160); m.cenario({ tipo: 'chave', situacao: 'invalida' }); m.avancar(20000);
  assert.equal(m.tela.tela, 'chave'); conferir(m, 'chave recusada');
  m.tocar('agora_nao'); assert.equal(m.tela.tela, 'inicio'); assert.ok(m.tem('Chave da Tuya recusada')); conferir(m, 'aviso fixo');
  const n = await criar([{ painel: 'p1', configurado: false }], 1000);
  if (n.alvo('abrir_portal')) { conferir(n, 'boas-vindas'); n.tocar('abrir_portal'); }
  conferir(n, 'portal');
  for (const [r, t] of [['senha_wifi_errada', 'Senha do Wi-Fi incorreta.'], ['chave_recusada', 'A Tuya não aceitou esta chave.'], ['regiao_desconhecida', 'Não reconheço a região desta chave.']]) {
    n.cenario({ tipo: 'portal_enviar', resultado: r }); assert.ok(n.tem('Testando') || n.tem(t)); n.avancar(15000); assert.ok(n.tem(t), r + ': ' + n.textos); conferir(n, 'portal ' + r);
  }
  n.cenario({ tipo: 'portal_enviar', resultado: 'ok' }); let viu = false;
  for (let k = 0; k < 200 && !viu; k++) { n.avancar(100); viu = n.tem('Tudo certo! Encontrei 8 aparelhos.'); if (viu) conferir(n, 'portal pronto'); }
  assert.ok(viu); n.avancar(8000); assert.equal(n.tela.tela, 'inicio');
});

test('T44: avisos de conexão e estados do cartão', async () => {
  const m = await criar();
  m.tocar('comodo/c1');
  const cartao = () => m.alvo('aparelho/tuya:falso-luz-2/switch_led').texto;
  assert.match(cartao(), /Desligada/);
  m.tocar('aparelho/tuya:falso-luz-2/switch_led'); assert.match(cartao(), /Ligando…/); m.avancar(4000); assert.match(cartao(), /Ligada/);
  m.cenario({ tipo: 'comando', comportamento: 'erro' }); m.tocar('aparelho/tuya:falso-luz-2/switch_led'); m.avancar(3000); assert.match(cartao(), /Não deu certo/); conferir(m, 'falhou'); m.avancar(6000);
  m.cenario({ tipo: 'comando', comportamento: 'aceita_mas_nao_executa' }); m.tocar('aparelho/tuya:falso-luz-2/switch_led'); m.avancar(8000); assert.match(cartao(), /Não consegui confirmar/); conferir(m, 'sem confirmação', true);
  m.cenario({ tipo: 'comando', comportamento: 'normal' });
  m.cenario({ tipo: 'aparelho', aparelho_id: 'falso-luz-2', online: false }); assert.match(cartao(), /Sem sinal/);
  m.cenario({ tipo: 'rede', internet: false }); m.avancar(50000); assert.ok(m.tem('Sem internet. Os botões não vão funcionar.')); conferir(m, 'sem internet');
  m.tocar('aparelho/tuya:falso-luz-1/switch_led'); assert.equal(m.tela.aviso, 'Sem conexão. Nada foi enviado.');
  m.ir('voltar', 'deck'); conferir(m, 'deck com aviso'); m.tocar('bloco/2-2'); assert.ok(m.tela.aviso || m.tela.dialogo); if (m.tela.dialogo) m.tocar('dialogo_nao'); m.tocar('deck');
  m.cenario({ tipo: 'rede', wifi: false }); m.avancar(30000); assert.ok(m.tem('Sem Wi-Fi. Tentando de novo.')); conferir(m, 'sem wifi');
  m.cenario({ tipo: 'rede', wifi: true, internet: true }); m.avancar(90000); assert.equal(m.e.conexao.estado, 'pronto');
});

test('T4: casa grande rola até o último e nada vaza', async () => {
  const m = await criar(); m.cenario({ tipo: 'casa', nome: 'grande' }); m.avancar(45000);
  const vistos = new Set();
  const rolar = (f) => { for (let k = 0; k < 14; k++) { conferir(m, 'grande', true); m.tela.alvos.forEach((a) => vistos.add(a.id)); f && f(); m.c.arrastar(0, [474, 230], [474, 110]); m.avancar(500); } };
  rolar(); const cs = [...vistos].filter((i) => i.startsWith('comodo/')); assert.equal(cs.length, 6);
  for (const c of cs) { m.tocar(c); rolar(); m.tocar('voltar'); }
  const aps = new Set([...vistos].filter((i) => i.startsWith('aparelho/')).map((i) => i.split('/')[1]));
  const e = m.e, devem = e.aparelhos.filter((a) => !a.oculto && a.id !== e.campainha.aparelho_id).map((a) => a.id);
  assert.equal(e.aparelhos.length, 30); assert.equal(devem.length, 28); assert.deepEqual([...aps].sort(), devem.sort());
});
test('T5: casa estranha mostra o que dá e não trava', async () => {
  const m = await criar(); m.cenario({ tipo: 'casa', nome: 'estranha' }); m.avancar(60000);
  let achou = false;
  for (const c of ['comodo/c1', 'comodo/c2']) { m.tocar(c); for (let k = 0; k < 5; k++) { conferir(m, 'estranha', true); achou ||= m.tem('Sem controle disponível'); m.c.arrastar(0, [474, 230], [474, 110]); m.avancar(300); } m.tocar('voltar'); }
  assert.ok(achou);
});

test('T12: arrastar a intensidade manda um comando só, ao soltar', async () => {
  const m = await criar(); m.ir('comodo/c1', 'aparelho/tuya:falso-luz-1/switch_led/detalhes');
  const a = m.alvo('faixa/bright_value'), antes = m.x.pedidos.comando;
  m.c.p[0].dedo(a.x + 200, a.y + (a.a >> 1), true); m.avancar(60);
  for (let k = 0; k < 20; k++) { m.c.p[0].dedo(a.x + 200 + k * 7, a.y + (a.a >> 1), true); m.avancar(40); }
  assert.equal(m.x.pedidos.comando, antes, 'nada sai enquanto arrasta');
  m.c.p[0].dedo(a.x + 333, a.y + (a.a >> 1), false); m.avancar(4000);
  assert.equal(m.x.pedidos.comando, antes + 1);
  const c = m.e.aparelhos.find((k) => k.id === 'tuya:falso-luz-1').controles.find((k) => k.codigo === 'bright_value');
  assert.ok(c.confirmado > 500 && c.confirmado <= c.max, 'valor ' + c.confirmado);
});

test('T43: o primeiro toque só acorda', async () => {
  const m = await criar(); const alvo = m.alvo('comodo/c1'); m.avancar(65000);
  assert.equal(m.tela.tela, 'repouso'); const brilho = m.x.brilho; assert.ok(brilho < m.e.painel_cfg.brilho);
  const n = m.x.pedidos.comando;
  m.c.toque(0, alvo.x + 60, alvo.y + 60); assert.equal(m.tela.tela, 'inicio'); assert.equal(m.x.pedidos.comando, n); assert.ok(m.x.brilho > brilho);
  m.tocar('comodo/c1'); assert.equal(m.tela.tela, 'comodo');
});
test('campainha passa na frente de qualquer deck, diálogo ou repouso, e devolve a tela', async () => {
  const m = await criar(); m.ir('deck', 'apagar_tudo'); assert.ok(m.tela.dialogo);
  m.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(200); assert.equal(m.tela.tela, 'campainha'); assert.ok(m.tela.alvos.every((a) => ['fechar', 'silenciar'].includes(a.id)));
  m.tocar('fechar'); assert.equal(m.tela.tela, 'inicio'); assert.equal(m.tela.deck, 'painel'); assert.equal(m.tela.dialogo, false);
  m.avancar(65000); assert.equal(m.tela.tela, 'repouso'); m.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(200); assert.equal(m.tela.tela, 'campainha');
});
test('T32 pela tela: ensinar o toque', async () => {
  const m = await criar(); m.ir('ajustes', 'ajuste/campainha', 'aprender');
  for (let k = 0; k < 60 && !m.tem('Aperte a campainha agora'); k++) m.avancar(1000);
  for (let k = 0; k < 3; k++) { assert.ok(m.tem(`(${k + 1} de 3)`), String(m.textos)); conferir(m, 'aprender'); m.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(15000); }
  const c = m.tela.alvos.find((a) => a.id.startsWith('candidato/')); assert.ok(c, String(m.textos)); conferir(m, 'candidatos', true); m.tocar(c.id);
  assert.equal(m.e.campainha.configurada, true);
});
test('sensor, fita RGB e luz simples: só o que o aparelho declarou', async () => {
  const m = await criar(); m.cenario({ tipo: 'casa', nome: 'sensores' }); m.avancar(45000);
  assert.ok(!m.tem('21,5 °C'), 'sem escolha, sem temperatura');
  m.ir('ajustes', 'ajuste/casa', 'comodo_cfg/c1', 'sensor/tuya:falso-termometro'); conferir(m, 'escolher sensor'); m.ir('voltar', 'voltar', 'voltar');
  assert.ok(m.tem('21,5 °C')); conferir(m, 'início com temperatura');
  m.ir('comodo/c1', 'aparelho/tuya:falso-termometro'); assert.ok(m.tem('Umidade: 58%')); assert.ok(m.tem('Bateria: 76%')); conferir(m, 'sensor'); m.tocar('voltar');
  m.tocar('aparelho/tuya:falso-fita/switch_led/detalhes'); m.tocar('cor/colour_data/120'); m.avancar(4000);
  assert.equal(m.e.aparelhos.find((a) => a.id === 'tuya:falso-fita').luz.h, 120); conferir(m, 'fita');
  m.ir('voltar', 'voltar', 'comodo/c2', 'aparelho/tuya:falso-simples/switch_led/detalhes');
  assert.ok(!m.tela.alvos.some((a) => /faixa|cor|opcao/.test(a.id))); conferir(m, 'luz simples');
});
test('clima: escolhido pela pessoa, com crédito; velho some', async () => {
  const m = await criar(); assert.equal(m.x.pedidos.clima, 0);
  m.c.p[0].intencao({ tipo: 'buscar_cidade', nome: 'Cidade Falsa' }); m.avancar(1000);
  assert.equal(m.tela.tela, 'clima'); conferir(m, 'cidades'); m.tocar('cidade/0'); m.avancar(1000); m.tocar('voltar');
  assert.ok(m.tem('23° Nuvens')); conferir(m, 'início com clima'); m.tocar('deck'); conferir(m, 'deck com clima'); m.tocar('deck'); m.ir('ajustes', 'ajuste/clima');
  m.c.arrastar(0, [474, 280], [474, 60]); m.avancar(500); assert.ok(m.tem('Open-Meteo.com')); 
  const antes = m.x.agora_ms; m.cenario({ tipo: 'clima', comportamento: 'falha' }); m.avancar(3 * 3600e3); assert.ok(m.x.agora_ms - antes >= 3 * 3600e3); m.c.toque(0, 240, 160); assert.ok(!m.tem('23°'));
});
test('T36 T37 T38: dois painéis, uma foto, um silêncio, a mesma tela', async () => {
  const m = await criar([{ painel: 'p1', papel: 'principal' }, { painel: 'p2', papel: 'secundario', semente: 7 }], 25000);
  const [a, b] = m.c.p; assert.equal(b.estado().aparelhos.length, 8);
  m.i = 1; m.ir('comodo/c1', 'aparelho/tuya:falso-luz-2/switch_led'); m.avancar(4000);
  const luz = (p) => p.estado().aparelhos.find((x) => x.id === 'tuya:falso-luz-2').controles[0].confirmado; assert.equal(luz(a), true); assert.equal(luz(b), true);
  a.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(12000);
  for (const p of [a, b]) { assert.equal(p.tela().tela, 'campainha'); assert.equal(p.estado().campainha.toque.foto.estado, 'pronta'); }
  assert.equal(a.extra().pedidos.alocar + b.extra().pedidos.alocar, 1);
  m.tocar('silenciar'); m.avancar(500); assert.equal(a.estado().campainha.toque.som, false);
  for (const t of m.c.trafego) assert.ok(!/sk-|switch_led|falso-luz/.test(t), 'rede local em claro');
});
test('medidas: só redesenha o que mudou', async () => {
  const m = await criar(); m.avancar(2000); m.c.p[0].zerarMedidas(); m.avancar(5000);
  assert.ok(m.x.medidas.quadros <= 2, 'parado não redesenha: ' + JSON.stringify(m.x.medidas));
});
test('consentimento da foto, toque de teste e casa vazia', async () => {
  const m = await criar(); m.ir('ajustes', 'ajuste/campainha', 'foto'); assert.equal(m.e.campainha.foto_permitida, false);
  m.tocar('foto'); assert.ok(m.tela.dialogo); conferir(m, 'consentimento'); m.tocar('dialogo_nao'); assert.equal(m.e.campainha.foto_permitida, false);
  const n = m.x.pedidos.alocar; m.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(3000); assert.ok(m.tem('Fotos estão desligadas neste sistema.')); assert.equal(m.x.pedidos.alocar, n); m.tocar('fechar');
  m.tocar('foto'); m.tocar('dialogo_sim'); assert.equal(m.e.campainha.foto_permitida, true);
  m.tocar('testar'); assert.ok(m.tem('Teste')); conferir(m, 'teste'); m.tocar('fechar');
  m.cenario({ tipo: 'casa', nome: 'vazia' }); m.ir('voltar', 'voltar'); m.avancar(30000); assert.ok(m.tem('Nenhum aparelho nesta conta.'), String(m.textos)); conferir(m, 'vazia');
});
