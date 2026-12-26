// Aceitação pela tela: clica com o dedo nos alvos e lê o que está escrito.
// O núcleo (T1–T41, T45, T47, T48) é provado em firmware/teste; aqui é a interface.
// node --test simulador/teste/aceitacao.test.js   (depois de compilar o simulador)
const test = require('node:test');
const assert = require('node:assert/strict');
const { criar, conferir } = require('./mao.js');

test('T42 T44: telas alcançadas pelo dedo, tamanhos, sobreposição e textos inteiros', async () => {
  const m = await criar();
  const visitar = (onde) => conferir(m, onde);
  visitar('início');
  for (const s of ['Sala', 'Cozinha', 'Escritório']) assert.ok(m.tem(s));
  m.tocar('comodo/c1'); visitar('cômodo');
  m.tocar('aparelho/tuya:falso-luz-1/switch_led/detalhes'); assert.equal(m.tela.tela, 'aparelho'); assert.ok(m.tem('50%')); visitar('luz'); m.tocar('mais'); assert.ok(m.tem('Intensidade')); visitar('aparelho'); m.tocar('voltar');
  m.ir('voltar', 'voltar', 'deck/painel'); m.assentar(); assert.equal(m.tela.deck, 'painel'); visitar('deck');
  m.tocar('bloco/1-0'); assert.equal(m.tela.tela, 'escolher_bloco'); visitar('escolher bloco');
  m.tocar('bloco_aparelho/tuya:falso-luz-2/switch_led'); assert.ok(m.tem('Abajur')); visitar('deck com aparelho');
  m.tocar('bloco/1-0'); m.avancar(4000); assert.equal(m.e.aparelhos.find((a) => a.id === 'tuya:falso-luz-2').controles[0].confirmado, true);
  m.tocar('deck/casa');
  m.tocar('campainha'); assert.ok(m.tem('Nenhum toque desde que o painel foi ligado.')); visitar('sem toques'); m.tocar('deck/casa');
  m.tocar('apagar_tudo'); assert.ok(m.tela.dialogo); assert.ok(m.tem('Desligar 5 aparelhos?')); visitar('diálogo'); m.tocar('dialogo_nao');
  m.tocar('ajustes'); visitar('ajustes');
  for (const [id, dentro] of [
    ['ajuste/casa', [['novo_comodo'], ['comodo_cfg/c1'], ['organizar/tuya:falso-luz-1']]],
    ['ajuste/campainha', [['escolher']]], ['ajuste/decks', [['bloco_cfg/painel/1-0']]], ['ajuste/clima', []],
    ['ajuste/painel', []], ['ajuste/outros', []], ['ajuste/diagnostico', []]]) {
    m.tocar(id); visitar(id);
    for (const [f] of dentro) { m.tocar(f); visitar(id + ' > ' + f); m.tocar('voltar'); }
    m.tocar('voltar'); assert.equal(m.tela.tela, 'ajustes', 'voltar de ' + id);
  }
  m.tocar('ajuste/outros'); m.tocar('codigo'); assert.ok(m.tem('digite este código:')); visitar('código');
});

test('T42 T44: campainha, foto, repouso, chave e configuração', async () => {
  const m = await criar();
  m.cenario({ tipo: 'foto', comportamento: 'pronta_apos_ms', ms: 4000 });
  m.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(200);
  assert.equal(m.tela.tela, 'campainha'); assert.ok(m.tem('Alguém na porta')); assert.ok(m.tem('Buscando foto')); conferir(m, 'tocou');
  assert.ok(m.x.sons >= 1);
  m.avancar(9000); assert.equal(m.e.campainha.toque.foto.estado, 'pronta'); conferir(m, 'com foto');
  m.tocar('silenciar'); conferir(m, 'silenciado'); m.tocar('fechar'); assert.equal(m.tela.tela, 'inicio');
  m.tocar('campainha'); conferir(m, 'toques'); m.tocar(m.tela.alvos.find((a) => a.id.startsWith('toque/')).id); assert.equal(m.tela.tela, 'foto'); conferir(m, 'foto guardada');
  const motivos = { nunca: 'A foto não chegou. A campainha pode estar dormindo.', recusada: 'A campainha recusou o pedido de foto.', erro_baixar: 'A foto chegou, mas não consegui abrir.', progressivo: 'A foto chegou, mas não consegui abrir.' };
  for (const [c, texto] of Object.entries(motivos)) {
    m.cenario({ tipo: 'foto', comportamento: c }); m.avancar(15000); m.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(58000);
    assert.ok(m.tem(texto), `${c}: ${m.textos}`); conferir(m, 'foto ' + c); m.tocar('fechar');
  }
  m.avancar(70000); assert.equal(m.tela.tela, 'repouso'); assert.ok(m.textos.some((t) => /^\d\d:\d\d$/.test(t))); assert.ok(m.tem('dezembro')); conferir(m, 'repouso');
  m.c.toque(0, 240, 160); m.cenario({ tipo: 'chave', situacao: 'invalida' }); m.avancar(20000);
  assert.equal(m.tela.tela, 'chave'); conferir(m, 'chave recusada');
  m.tocar('agora_nao'); assert.equal(m.tela.tela, 'inicio'); assert.ok(m.tem('Chave da Tuya recusada')); conferir(m, 'aviso fixo');
  const n = await criar([{ painel: 'p1', configurado: false }], 1000);
  if (n.alvo('abrir_portal')) { conferir(n, 'boas-vindas'); n.tocar('abrir_portal'); }
  conferir(n, 'portal');
  for (const [r, t] of [['senha_wifi_errada', 'A senha do Wi-Fi da sua casa não funcionou.'], ['chave_recusada', 'A Tuya não aceitou esta chave.'], ['regiao_desconhecida', 'Não reconheço a região desta chave.']]) {
    n.cenario({ tipo: 'portal_enviar', resultado: r }); assert.ok(n.tem('Testando') || n.tem(t)); n.avancar(15000); assert.ok(n.tem(t), r + ': ' + n.textos); conferir(n, 'portal ' + r);
  }
  n.cenario({ tipo: 'cofre', cheio: true }); n.cenario({ tipo: 'portal_enviar', resultado: 'ok' });
  assert.ok(n.tem('Não consegui guardar')); conferir(n, 'portal sem memória'); n.cenario({ tipo: 'cofre', cheio: false });
  n.cenario({ tipo: 'portal_enviar', resultado: 'ok' }); let viu = false;
  for (let k = 0; k < 200 && !viu; k++) { n.avancar(100); viu = n.tem('Tudo certo! Encontrei 8 aparelhos.'); if (viu) conferir(n, 'portal pronto'); }
  assert.ok(viu); n.avancar(8000); assert.equal(n.tela.tela, 'inicio');
});

test('T44: avisos de conexão e estados do cartão', async () => {
  const m = await criar();
  m.tocar('comodo/c1');
  const cartao = () => m.alvo('aparelho/tuya:falso-luz-2/switch_led').texto;
  assert.match(cartao(), /Desligada/);
  m.tocar('aparelho/tuya:falso-luz-2/switch_led'); assert.match(cartao(), /Ligando…/); m.avancar(4000); assert.match(cartao(), /20%/);  // ligada: o cartão mostra a intensidade
  m.cenario({ tipo: 'comando', comportamento: 'erro' }); m.tocar('aparelho/tuya:falso-luz-2/switch_led'); m.avancar(3000); assert.match(cartao(), /Não deu certo/); conferir(m, 'falhou'); m.avancar(6000);
  m.cenario({ tipo: 'comando', comportamento: 'aceita_mas_nao_executa' }); m.tocar('aparelho/tuya:falso-luz-2/switch_led'); m.avancar(8000); assert.match(cartao(), /Não consegui confirmar/); conferir(m, 'sem confirmação', true);
  m.cenario({ tipo: 'comando', comportamento: 'normal' });
  m.tocar('voltar'); m.cenario({ tipo: 'cofre', cheio: true }); m.c.p[0].intencao({ v: 1, tipo: 'criar_comodo', nome: 'Porão' }); m.avancar(300);
  assert.ok(m.tem('Não consegui guardar uma mudança. Ela some se o painel desligar.')); conferir(m, 'sem memória'); m.cenario({ tipo: 'cofre', cheio: false }); m.avancar(61000);
  assert.ok(!m.tem('Não consegui guardar')); m.tocar('comodo/c1');
  m.cenario({ tipo: 'aparelho', aparelho_id: 'falso-luz-2', online: false }); assert.match(cartao(), /Sem sinal/);
  m.cenario({ tipo: 'rede', internet: false }); m.avancar(50000); assert.ok(m.tem('Sem internet. Os botões não vão funcionar.')); conferir(m, 'sem internet');
  m.tocar('aparelho/tuya:falso-luz-1/switch_led'); assert.equal(m.tela.aviso, 'Sem conexão. Nada foi enviado.');
  m.ir('voltar', 'deck/painel'); conferir(m, 'deck com aviso'); m.ir('deck/casa', 'apagar_tudo'); assert.ok(m.tela.aviso || m.tela.dialogo); if (m.tela.dialogo) m.tocar('dialogo_nao');
  m.cenario({ tipo: 'rede', wifi: false }); m.avancar(30000); assert.ok(m.tem('Sem Wi-Fi. Tentando de novo.')); conferir(m, 'sem wifi');
  m.cenario({ tipo: 'rede', wifi: true, internet: true }); m.avancar(90000); assert.equal(m.e.conexao.estado, 'pronto');
});

test('T4: casa grande rola até o último e nada vaza', async () => {
  const m = await criar(); m.cenario({ tipo: 'casa', nome: 'grande' }); m.avancar(45000);
  const vistos = new Set();
  const rolar = () => { for (let k = 0; k < 6; k++) { conferir(m, 'grande', true); m.tela.alvos.forEach((a) => vistos.add(a.id)); m.passar(1); } };
  rolar(); const cs = [...vistos].filter((i) => i.startsWith('comodo/')); assert.equal(cs.length, 6);
  for (const c of cs) { m.tocar(c); rolar(); m.tocar('voltar'); }
  const aps = new Set([...vistos].filter((i) => i.startsWith('aparelho/')).map((i) => i.split('/')[1]));
  const e = m.e, devem = e.aparelhos.filter((a) => !a.oculto && a.id !== e.campainha.aparelho_id).map((a) => a.id);
  assert.equal(e.aparelhos.length, 30); assert.equal(devem.length, 28); assert.deepEqual([...aps].sort(), devem.sort());
});
test('T5: casa estranha mostra o que dá e não trava', async () => {
  const m = await criar(); m.cenario({ tipo: 'casa', nome: 'estranha' }); m.avancar(60000);
  let achou = false;
  for (const c of ['comodo/c1', 'comodo/c2']) { m.tocar(c); for (let k = 0; k < 5; k++) { conferir(m, 'estranha', true); achou ||= m.tem('Sem controle'); m.passar(1); } m.tocar('voltar'); }
  assert.ok(achou);
});

test('T12: arrastar a intensidade manda um comando só, ao soltar', async () => {
  const m = await criar(); m.ir('comodo/c1', 'aparelho/tuya:falso-luz-1/switch_led/detalhes');
  const a = m.alvo('faixa/bright_value'), antes = m.x.pedidos.comando;
  m.assentar();
  const no = (v) => [a.x + (a.l >> 1), Math.round(a.y + a.a * (1 - v / 100))];  // embaixo 0, em cima 100
  m.c.p[0].dedo(...no(40), true); m.avancar(60);
  for (let k = 0; k <= 20; k++) { m.c.p[0].dedo(...no(40 + k * 2), true); m.avancar(40); }
  assert.equal(m.x.pedidos.comando, antes, 'nada sai enquanto arrasta');
  m.c.p[0].dedo(...no(80), false); m.avancar(4000);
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
  const m = await criar(); m.tocar('apagar_tudo'); assert.ok(m.tela.dialogo);
  m.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(200); assert.equal(m.tela.tela, 'campainha'); assert.ok(m.tela.alvos.every((a) => ['fechar', 'silenciar'].includes(a.id)));
  m.tocar('fechar'); assert.equal(m.tela.tela, 'inicio'); assert.equal(m.tela.deck, 'casa'); assert.equal(m.tela.dialogo, false); m.tocar('deck/painel');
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
  assert.ok(!m.tem('21,5'), 'sem escolha, sem temperatura');
  m.ir('ajustes', 'ajuste/casa', 'comodo_cfg/c1', 'sensor/tuya:falso-termometro'); conferir(m, 'escolher sensor'); m.ir('voltar', 'voltar', 'deck/casa');
  m.assentar(); assert.ok(m.tem('21,5°')); conferir(m, 'início com temperatura');
  m.ir('comodo/c1', 'aparelho/tuya:falso-termometro'); m.assentar(); for (const t of ['Umidade', '58%', 'Bateria', '76%', '21,5', '°C']) assert.ok(m.tem(t), t); conferir(m, 'sensor'); m.tocar('voltar');
  m.tocar('aparelho/tuya:falso-fita/switch_led/detalhes'); m.tocar('cor/colour_data/135'); m.avancar(4000);
  assert.equal(m.e.aparelhos.find((a) => a.id === 'tuya:falso-fita').luz.h, 135); conferir(m, 'fita');
  m.ir('voltar', 'voltar', 'comodo/c2'); m.assentar(); assert.ok(m.alvo('aparelho/tuya:falso-simples/switch_led'));
  assert.ok(!m.alvo('aparelho/tuya:falso-simples/switch_led/detalhes'), 'só liga e desliga: não há o que ajustar'); conferir(m, 'luz simples');
});
test('clima: escolhido pela pessoa, com crédito; velho some', async () => {
  const m = await criar(); assert.equal(m.x.pedidos.clima, 0);
  m.c.p[0].intencao({ tipo: 'buscar_cidade', nome: 'Cidade Falsa' }); m.avancar(1000);
  assert.equal(m.tela.tela, 'clima'); conferir(m, 'cidades'); m.tocar('cidade/0'); m.avancar(1000); m.tocar('voltar');
  m.assentar(); assert.ok(m.tem('23°')); conferir(m, 'início com clima'); m.tocar('deck/painel'); conferir(m, 'deck com clima');
  for (const t of ['Cidade Falsa', 'Dom', '30°']) assert.ok(m.tem(t), 'previsão: ' + m.textos);
  m.cenario({ tipo: 'clima', comportamento: 'sem_previsao' }); m.avancar(3600e3); m.c.toque(0, 470, 5); m.assentar(); assert.ok(m.tem('Nuvens') && m.tem('23°') && !m.tem('30°'), 'sem previsão, só o tempo de agora: ' + m.textos); conferir(m, 'sem previsão'); m.cenario({ tipo: 'clima', comportamento: 'normal' }); m.tocar('deck/casa'); m.ir('ajustes', 'ajuste/clima');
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
  m.tocar('testar'); m.assentar(); assert.ok(m.tem('Teste')); conferir(m, 'teste'); m.tocar('fechar');
  m.cenario({ tipo: 'casa', nome: 'vazia' }); m.ir('voltar', 'deck/casa'); m.avancar(30000); assert.ok(m.tem('Nenhum aparelho nesta conta.'), String(m.textos)); conferir(m, 'vazia');
});
