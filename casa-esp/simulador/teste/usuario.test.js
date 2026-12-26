// O que o teste de usuário (docs/07) achou na tela: gestos, guardas e palavras.
// Cada teste falhou antes do conserto. Os números P são os do relatório.
const test = require('node:test');
const assert = require('node:assert/strict');
const { criar, conferir } = require('./mao.js');

const LUZ1 = 'aparelho/tuya:falso-luz-1/switch_led', LUZ2 = 'aparelho/tuya:falso-luz-2/switch_led';
const controle = (m, id, cod) => m.e.aparelhos.find((a) => a.id === 'tuya:' + id).controles.find((c) => c.codigo === cod);
const meio = (a, fx = 0.5, fy = 0.5) => [Math.round(a.x + a.l * fx), Math.round(a.y + a.a * fy)];
const pedidos = (m) => m.x.pedidos.comando;
const cortados = (m) => m.tela.textos.filter((t) => t.reticencias).map((t) => t.t);
const dedoPor = (m, pts, ms = 20) => { for (const [x, y] of pts) { m.c.p[m.i].dedo(x, y, true); m.avancar(ms); } const [x, y] = pts.at(-1); m.c.p[m.i].dedo(x, y, false); m.avancar(60); };
const reta = (de, ate, n = 12) => Array.from({ length: n + 1 }, (_, k) => [Math.round(de[0] + (ate[0] - de[0]) * k / n), Math.round(de[1] + (ate[1] - de[1]) * k / n)]);
const tocarCampainha = (m, espera = 0) => { assert.ok(m.c.p[m.i].cenario({ tipo: 'tocar', via: 'direto' })); m.avancar(espera); };
const maisDaLuz = async (luz) => { const m = await criar(); m.ir('comodo/c1', luz + '/detalhes', 'mais'); m.assentar(); return m; };

test('P1: toque duplo só abre a tela; não aciona o que apareceu debaixo do dedo', async () => {
  const m = await criar();
  for (const comodo of ['comodo/c1', 'comodo/c2', 'comodo/c3']) for (const vao of [60, 120, 200, 300, 400]) for (const [fx, fy] of [[0.3, 0.3], [0.7, 0.5], [0.3, 0.8]]) {
    m.assentar(); const n = pedidos(m), antes = JSON.stringify(m.e.aparelhos.map((a) => a.controles.map((c) => c.desejado)));
    const p = meio(m.alvo(comodo), fx, fy);
    m.c.p[0].dedo(...p, true); m.avancar(60); m.c.p[0].dedo(...p, false); m.avancar(vao);
    m.c.p[0].dedo(...p, true); m.avancar(60); m.c.p[0].dedo(...p, false); m.avancar(300);
    assert.equal(m.tela.tela, 'comodo', `${comodo} ${vao} ms`); assert.equal(pedidos(m), n, `${comodo} ${vao} ms em ${p}`);
    assert.equal(JSON.stringify(m.e.aparelhos.map((a) => a.controles.map((c) => c.desejado))), antes);
    m.tocar('voltar');
  }
});
test('P1: a guarda é curta, vale também para diálogo e campainha, e não prende "voltar"', async () => {
  const m = await criar(); m.assentar();
  m.c.toque(0, ...meio(m.alvo('comodo/c1'))); m.avancar(440);  // meio segundo depois de abrir, tudo responde
  const n = pedidos(m); m.c.toque(0, ...meio(m.alvo(LUZ2), 0.3)); m.avancar(1000); assert.equal(pedidos(m), n + 1, 'demorou a aceitar o toque');
  m.assentar(); m.c.toque(0, ...meio(m.alvo('apagar_comodo'))); m.assentar(); assert.ok(m.tela.dialogo);
  const k = pedidos(m), nao = meio(m.alvo('dialogo_nao')); m.c.toque(0, ...nao); m.c.toque(0, ...nao); m.avancar(1000);
  assert.equal(m.tela.dialogo, false); assert.equal(pedidos(m), k, 'o segundo toque em Cancelar caiu num cartão');
  tocarCampainha(m, 2000); const x = meio(m.alvo('fechar')); m.c.toque(0, ...x); m.c.toque(0, ...x); m.avancar(1000);
  assert.equal(m.tela.tela, 'comodo'); assert.equal(pedidos(m), k, 'o segundo toque em Fechar caiu num cartão');
  m.tocar('voltar'); m.c.toque(0, ...meio(m.alvo('comodo/c1'))); m.avancar(60); m.c.toque(0, 28, 28); assert.equal(m.tela.tela, 'inicio');
});
test('P2: rolar por cima de uma faixa rola a lista e não muda nada', async () => {
  const m = await maisDaLuz(LUZ1), a = m.alvo('faixa/bright_value'), n = pedidos(m), v = a.valor;
  for (const fx of [0.2, 0.5, 0.9]) {
    m.assentar(); const q = m.alvo('faixa/bright_value'), y = q.y; const p = meio(q, fx);
    m.c.p[0].dedo(...p, true); m.avancar(60); assert.equal(m.alvo('faixa/bright_value').valor, v, 'mudou só de encostar');
    dedoPor(m, reta(p, [p[0] + 12, p[1] - 90])); m.assentar();
    const d = m.alvo('faixa/bright_value'); assert.ok(!d || d.y < y - 20, `não rolou: ${y} → ${d && d.y}`); if (d) assert.equal(d.valor, v);
    m.c.arrastar(0, [474, 130], [474, 300]); m.assentar();
  }
  const q = m.alvo('faixa/bright_value'), p = meio(q, 0.3);  // começou para cima: depois disso, ir para o lado não vale
  dedoPor(m, [...reta(p, [p[0], p[1] - 40]), ...reta([p[0], p[1] - 40], [p[0] + 200, p[1] - 40])]); m.avancar(4000);
  assert.equal(pedidos(m), n); assert.equal(m.alvo('faixa/bright_value')?.valor ?? v, v);
});
test('P2: para o lado muda o valor, com um envio, mesmo se o dedo oscilar; e um toque também vale', async () => {
  const m = await maisDaLuz(LUZ1); let a = m.alvo('faixa/bright_value'), n = pedidos(m); const y = a.y;
  dedoPor(m, [...reta(meio(a, 0.3), meio(a, 0.6)), ...reta(meio(a, 0.6), [meio(a, 0.9)[0], meio(a)[1] - 45])]); m.avancar(4000);
  assert.equal(pedidos(m), n + 1); assert.ok(controle(m, 'falso-luz-1', 'bright_value').confirmado > 850); assert.equal(m.alvo('faixa/bright_value').y, y, 'a lista andou junto');
  m.assentar(); a = m.alvo('faixa/bright_value'); m.c.toque(0, ...meio(a, 0.25)); m.avancar(4000);
  assert.equal(pedidos(m), n + 2); assert.ok(controle(m, 'falso-luz-1', 'bright_value').confirmado < 300);
});
test('P2: no trilho de tom deitado, subir ou descer o dedo também não muda nada', async () => {
  const m = await criar(); m.cenario({ tipo: 'casa', nome: 'sensores' }); m.avancar(45000);
  m.ir('comodo/c1', 'aparelho/tuya:falso-fita/switch_led/detalhes', 'mais'); m.assentar();
  for (const id of ['faixa/bright_value', 'faixa/temp_value']) {
    for (let k = 0; k < 8 && (!m.alvo(id) || m.alvo(id).parcial); k++) m.passar(1);
    m.assentar(); const a = m.alvo(id); assert.ok(a, id); const n = pedidos(m);
    dedoPor(m, reta(meio(a, 0.8), [meio(a, 0.8)[0] + 8, meio(a)[1] - 60])); m.avancar(1000); assert.equal(pedidos(m), n, id); m.assentar(); const b = m.alvo(id); assert.equal(b?.valor ?? a.valor, a.valor);
    if (!b || b.parcial) { m.c.arrastar(0, [474, 130], [474, 200]); m.assentar(); } const c = m.alvo(id); assert.ok(c && !c.parcial, id);
    dedoPor(m, reta(meio(c, 0.2), meio(c, 0.8))); m.avancar(4000); assert.ok(pedidos(m) > n, a.id);
  }
});
test('P3: o toque dado enquanto o aviso chega não fecha nem silencia', async () => {
  for (const espera of [0, 100, 200, 300, 400, 600]) for (const id of ['fechar', 'silenciar']) {
    const m = await criar([{ painel: 'p1' }], 12000); m.assentar(); tocarCampainha(m, 1000); const p = meio(m.alvo(id)); m.tocar('fechar'); m.avancar(15000);
    tocarCampainha(m, espera); m.c.toque(0, ...p); m.avancar(300);
    assert.equal(m.tela.tela, 'campainha', `${id} ${espera} ms`); assert.equal(m.e.campainha.toque.som, true, `${id} ${espera} ms`);
  }
  const m = await criar([{ painel: 'p1' }], 12000); tocarCampainha(m, 800); m.c.toque(0, ...meio(m.alvo('fechar'))); m.avancar(300); assert.equal(m.tela.tela, 'inicio', 'depois disso, fecha na hora');
});
test('P5: visita perdida aparece no repouso e no Início, sem alarme, até alguém olhar', async () => {
  const m = await criar(); m.avancar(30000); const PERDIDA = /Alguém tocou às \d\d:\d\d/, ha = () => PERDIDA.test(m.textos.join(' ').replace(/\n/g, ' '));
  tocarCampainha(m, 3000); m.tocar('fechar'); m.assentar(); assert.ok(!ha(), 'quem fechou já viu');
  m.avancar(20000); tocarCampainha(m, 180000); assert.equal(m.tela.tela, 'repouso'); assert.ok(ha(), String(m.textos)); conferir(m, 'repouso com visita');
  m.c.toque(0, 240, 160); m.assentar(); assert.equal(m.tela.tela, 'inicio'); assert.ok(ha(), String(m.textos)); assert.ok(!m.tela.alvos.some((a) => a.id === 'aviso')); conferir(m, 'início com visita');
  tocarCampainha(m, 62000); m.assentar(); assert.ok(m.tem('2 visitas'), String(m.textos)); conferir(m, 'início com duas');
  m.tocar('campainha'); assert.equal(m.tela.tela, 'toques'); m.tocar('deck/casa'); m.assentar(); assert.ok(!ha() && !m.tem('visitas')); m.avancar(70000); assert.equal(m.tela.tela, 'repouso'); assert.ok(!ha());
});
test('P6: mexer na faixa ou no modo de uma luz apagada acende, como na coluna', async () => {
  for (const id of ['faixa/bright_value', 'opcao/work_mode/scene']) {
    const m = await maisDaLuz(LUZ2); assert.equal(controle(m, 'falso-luz-2', 'switch_led').confirmado, false);
    m.tocar(id); m.avancar(6000); assert.equal(controle(m, 'falso-luz-2', 'switch_led').confirmado, true, id);
  }
});
test('P8: o aviso antes da configuração aparece inteiro, nos dois caminhos', async () => {
  const m = await criar(); m.ir('ajustes', 'ajuste/wifi'); assert.ok(m.tela.dialogo); conferir(m, 'Wi-Fi e chave'); assert.ok(m.tem('sendo testada.')); m.ir('dialogo_nao', 'ajuste/clima', 'digitar_cidade'); assert.ok(m.tela.dialogo); conferir(m, 'cidade');
});
test('P9: Apagar tudo mostra que começou, diz quando terminou e quem falhou', async () => {
  const m = await criar(); m.ir('apagar_tudo', 'dialogo_sim'); m.avancar(20); assert.equal(m.tela.aviso, 'Desligando 4 aparelhos…');
  let fim = ''; for (let k = 0; k < 200 && fim !== 'Tudo desligado.'; k++) { m.avancar(100); fim = m.tela.aviso; } assert.equal(fim, 'Tudo desligado.');
  const n = await criar(); n.cenario({ tipo: 'comando', comportamento: 'erro', aparelho_id: 'falso-luz-1' }); n.ir('apagar_tudo', 'dialogo_sim');
  let viu = false; for (let k = 0; k < 100 && !viu; k++) { n.avancar(100); viu = n.tem('Desliguei 3 de 4. Faltou: Luz da sala.'); assert.notEqual(n.tela.aviso, 'Tudo desligado.'); } assert.ok(viu, String(n.textos)); conferir(n, 'grupo parcial');
});
test('P10: a falha que chega depois de sair do cômodo diz de quem é', async () => {
  for (const c of ['erro', 'aceita_mas_nao_executa']) {
    const m = await criar(); m.cenario({ tipo: 'comando', comportamento: c }); m.ir('comodo/c1', LUZ2); m.c.toque(0, 28, 28);
    let viu = ''; for (let k = 0; k < 120 && !/Abajur/.test(viu); k++) { m.avancar(100); viu = m.tela.aviso || ''; } assert.match(viu, /^Abajur: /, c);
  }
  const m = await criar(); m.cenario({ tipo: 'comando', comportamento: 'erro' }); m.ir('comodo/c1', LUZ2);
  for (let k = 0; k < 50; k++) { m.avancar(100); assert.ok(!m.tela.aviso, 'no cômodo, o próprio cartão já diz'); }
});
test('P11 P15: o aviso leva a quem resolve', async () => {
  const m = await criar(); m.cenario({ tipo: 'chave', situacao: 'invalida' }); m.avancar(20000); m.tocar('agora_nao'); assert.ok(m.tem('Chave da Tuya recusada')); conferir(m, 'chave');
  m.tocar('aviso'); assert.equal(m.tela.tela, 'chave'); assert.ok(m.alvo('trocar_chave'));
  const n = await criar([{ painel: 'p1', configurado: false }], 1000); if (n.alvo('abrir_portal')) n.tocar('abrir_portal');
  n.cenario({ tipo: 'portal_enviar', resultado: 'ok' }); n.avancar(40000); n.assentar(); assert.ok(n.tem('Campainha ainda não configurada'), String(n.textos)); conferir(n, 'recém-configurado');
  n.tocar('aviso'); assert.equal(n.tela.tela, 'ajuste_campainha');
});
test('T5 P12: nada cortado nem em inglês; "Cor" só para quem tem cor', async () => {
  const m = await criar(); m.cenario({ tipo: 'casa', nome: 'estranha' }); m.avancar(60000); let achou = false;
  for (const c of ['comodo/c1', 'comodo/c2']) { m.tocar(c); for (let k = 0; k < 5; k++) { m.assentar(); achou ||= m.tem('Sem controle'); assert.deepEqual(cortados(m).filter((t) => /Sem controle/.test(t)), []); m.passar(1); } m.tocar('voltar'); } assert.ok(achou);
  const n = await maisDaLuz(LUZ1), vistos = new Set(), alvos = new Set();
  for (let k = 0; k < 6; k++) { n.textos.forEach((t) => vistos.add(t)); n.tela.alvos.forEach((a) => alvos.add(a.id)); n.passar(1); }
  assert.ok(![...vistos].some((t) => /disturb/i.test(t)), [...vistos].join('|')); assert.ok([...vistos].some((t) => t.includes('Não perturbe'))); assert.ok(alvos.has('opcao/work_mode/scene')); assert.ok(!alvos.has('opcao/work_mode/colour'));
});
test('T20 P16: sem avisos ao vivo, o cartão diz o estado e a dúvida; o Início também', async () => {
  const m = await criar(); m.avancar(25000); m.cenario({ tipo: 'ws', acao: 'recusar_1008' }); m.c.toque(0, 470, 5); m.avancar(30000); assert.equal(m.e.conexao.desatualizado, true);
  m.assentar(); assert.match(m.alvo('comodo/c1').texto, /2 ligados( · pode ter mudado|\?)/); assert.match(m.alvo('comodo/c2').texto, /1 ligado( · pode ter mudado|\?)/); conferir(m, 'início em dúvida');
  m.tocar('comodo/c1'); assert.match(m.alvo(LUZ1).texto, /Ligada.*pode ter mudado/s); conferir(m, 'cômodo em dúvida');
  m.tocar(LUZ2); m.avancar(5000); assert.match(m.alvo(LUZ2).texto, /Ligada(.*pode ter mudado|\?)/s); m.tocar(LUZ1 + '/detalhes'); conferir(m, 'luz em dúvida');
});
test('P13 P17: cada palavra quer dizer uma coisa só', async () => {
  const m = await criar(); m.tocar('ajustes'); assert.ok(!m.tem('deck'));  m.tocar('ajuste/decks'); assert.ok(!m.tem('deck')); assert.ok(m.tem('Painel')); m.ir('voltar', 'deck/casa', 'ajustes');
  m.ir('ajuste/casa', 'comodo_cfg/c1', 'apagar_este_comodo'); assert.ok(m.tem('Excluir o cômodo Sala?')); conferir(m, 'excluir'); m.ir('dialogo_nao', 'voltar', 'voltar', 'deck/casa', 'ajustes', 'ajuste/painel', 'apagar_config'); assert.ok(m.tem('Restaurar')); conferir(m, 'restaurar');
  m.ir('dialogo_nao', 'voltar', 'deck/casa'); m.assentar(); assert.ok(m.tem('Apagar tudo')); assert.ok(!m.tem('Desligar tudo')); conferir(m, 'casa');  // apagar é sempre luz; o que some da configuração é excluir ou restaurar
});
test('P14: a senha errada é a da casa, e a tela diz o que fazer', async () => {
  const n = await criar([{ painel: 'p1', configurado: false }], 1000); if (n.alvo('abrir_portal')) n.tocar('abrir_portal');
  n.cenario({ tipo: 'portal_enviar', resultado: 'senha_wifi_errada' }); n.avancar(15000); assert.ok(n.tem('A senha do Wi-Fi da sua casa não funcionou.')); assert.ok(n.tem('Entre de novo na rede abaixo')); conferir(n, 'senha');
});
test('P18: virar campainha pede confirmação', async () => {
  const m = await criar(), antes = m.e.campainha.aparelho_id; m.ir('ajustes', 'ajuste/campainha', 'escolher', 'campainha/tuya:falso-luz-1');
  assert.ok(m.tela.dialogo); assert.equal(m.e.campainha.aparelho_id, antes); conferir(m, 'trocar campainha'); m.tocar('dialogo_nao'); assert.equal(m.e.campainha.aparelho_id, antes);
  m.ir('campainha/tuya:falso-luz-1', 'dialogo_sim'); assert.equal(m.e.campainha.aparelho_id, 'tuya:falso-luz-1');
});
