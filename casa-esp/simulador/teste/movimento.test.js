// O movimento e as atualizações: mudar de estado nunca atrapalha o dedo, a
// passagem de tela nem a campainha; e nada acende antes da confirmação.
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { criar, conferir } = require('./mao.js');

const LUZ1 = 'aparelho/tuya:falso-luz-1/switch_led', LUZ2 = 'aparelho/tuya:falso-luz-2/switch_led';
const mudouFora = (m, id, codigo, valor) => assert.ok(m.c.p[m.i].cenario({ tipo: 'mudou_fora', aparelho_id: id, codigo, valor }));
const controle = (m, id, cod) => m.e.aparelhos.find((a) => a.id === 'tuya:' + id).controles.find((c) => c.codigo === cod);
const noArco = (a, g) => [Math.round(a.x + a.l / 2 + 110 * Math.cos(g * Math.PI / 180)), Math.round(a.y + a.a / 2 + 110 * Math.sin(g * Math.PI / 180))];
const cor = (m, x, y) => { const v = m.c.p[m.i].quadro()[y * 480 + x]; return [(v >> 11) << 3, ((v >> 5) & 63) << 2, (v & 31) << 3]; };
// Quadros e área redesenhada durante uma ação.
const medir = (m, f) => { m.c.p[m.i].zerarMedidas(); f(); const q = m.x.medidas; return { quadros: q.quadros, media: q.quadros ? q.area_px / q.quadros : 0, pior: q.area_max_px }; };
const abrirLuz = async () => { const m = await criar(); m.ir('comodo/c1', LUZ1 + '/detalhes'); m.assentar(); return m; };

test('arrastar o arco: o estado que chega no meio não puxa o valor nem cancela o dedo', async () => {
  const m = await abrirLuz(), a = m.alvo('faixa/bright_value'), n = m.x.pedidos.comando, p = m.c.p[0];
  p.dedo(...noArco(a, 270), true); m.avancar(60);
  for (let g = 270; g <= 360; g += 5) {
    p.dedo(...noArco(a, g), true); m.avancar(40);
    if (g === 290) mudouFora(m, 'falso-luz-1', 'bright_value', 100);          // o próprio valor, por outra pessoa
    if (g === 310) mudouFora(m, 'falso-luz-2', 'switch_led', true);           // outro aparelho
    if (g === 330) p.cenario({ tipo: 'aparelho', aparelho_id: 'falso-tomada-1', online: false });
    const v = m.alvo('faixa/bright_value');
    assert.equal(v.dedo, true, 'perdeu o dedo em ' + g);
    assert.ok(Math.abs(v.valor - (g - 135) / 2.7) < 3, `em ${g}° mostra ${v.valor}`);
    assert.ok(m.textos.includes(String(v.valor)), 'o número acompanha');
  }
  assert.equal(m.x.pedidos.comando, n);
  p.dedo(...noArco(a, 360), false); m.avancar(5000);
  assert.equal(m.x.pedidos.comando, n + 1); assert.ok(controle(m, 'falso-luz-1', 'bright_value').confirmado > 700);
});
test('soltar o arco com erro: volta ao valor certo, sem fingir', async () => {
  const m = await abrirLuz(), a = m.alvo('faixa/bright_value'), p = m.c.p[0]; m.cenario({ tipo: 'comando', comportamento: 'erro' });
  p.dedo(...noArco(a, 270), true); m.avancar(60); p.dedo(...noArco(a, 380), true); m.avancar(60); p.dedo(...noArco(a, 380), false); m.avancar(60);
  assert.ok(m.tem('Ajustando…')); m.avancar(3000); assert.equal(m.alvo('faixa/bright_value').valor, 50); assert.ok(m.tem('Não deu certo'));
});
test('o miolo do arco não muda a luz; mexer na luz apagada acende', async () => {
  const m = await abrirLuz(), a = m.alvo('faixa/bright_value'), p = m.c.p[0], n = m.x.pedidos.comando;
  m.c.toque(0, a.x + a.l / 2, a.y + a.a / 2); m.avancar(1000); assert.equal(m.x.pedidos.comando, n);
  m.tocar('controle/switch_led'); m.avancar(4000); assert.equal(controle(m, 'falso-luz-1', 'switch_led').confirmado, false);
  m.c.toque(0, ...noArco(a, 380)); m.avancar(5000);
  assert.equal(controle(m, 'falso-luz-1', 'switch_led').confirmado, true); assert.ok(controle(m, 'falso-luz-1', 'bright_value').confirmado > 800);
});
test('páginas seguem o dedo, com o estado mudando no meio, e não tocam em nada', async () => {
  const m = await criar(), p = m.c.p[0], x0 = m.alvo('comodo/c2').x, n = m.x.pedidos.comando;
  p.dedo(420, 150, true); m.avancar(40);
  for (let k = 1; k <= 12; k++) {
    p.dedo(420 - k * 25, 150, true); m.avancar(20);
    if (k % 3 === 0) mudouFora(m, 'falso-luz-2', 'switch_led', k % 2 === 0);
  }
  const meio = m.alvo('comodo/c2'); assert.ok(!meio || Math.abs(meio.x + meio.l - (x0 + 228 - 300)) < 30, 'a página não acompanha o dedo');
  p.dedo(120, 150, false); m.avancar(40); mudouFora(m, 'falso-luz-1', 'switch_led', false); m.assentar();
  assert.equal(m.tela.deck, 'painel'); assert.equal(m.tela.tela, 'inicio'); assert.equal(m.x.pedidos.comando, n);
  assert.equal(m.alvo('bloco/0-2').x, 8, 'a página não assentou no lugar');
  // um arrasto curto volta
  m.c.arrastar(0, [200, 150], [230, 150]); m.assentar(); assert.equal(m.tela.deck, 'painel'); assert.equal(m.alvo('bloco/0-2').x, 8);
});
test('passagem de tela: não trava o toque, aguenta mudanças e não deixa restos', async () => {
  const m = await criar(); let a = m.alvo('comodo/c1');
  m.c.toque(0, a.x + 60, a.y + 60); mudouFora(m, 'falso-luz-2', 'switch_led', true); m.avancar(40);
  assert.equal(m.tela.tela, 'comodo'); assert.equal(m.tela.animando, true); assert.ok(!m.alvo('comodo/c2'), 'a tela que sai ainda responde');
  mudouFora(m, 'falso-luz-1', 'switch_led', false); m.avancar(80);
  a = m.alvo('voltar'); assert.ok(a, 'o alvo novo só aparece no fim'); m.c.toque(0, 28, 28); assert.equal(m.tela.tela, 'inicio', 'toque no meio da passagem');
  m.assentar(); conferir(m, 'depois de voltar'); assert.equal(m.tela.animando, false);
  for (let k = 0; k < 4; k++) m.ir('comodo/c1', 'voltar', 'ajustes', 'voltar', 'deck/painel', 'deck/casa');  // aquece
  const antes = m.x.memoria; for (let k = 0; k < 25; k++) m.ir('comodo/c1', LUZ1 + '/detalhes', 'voltar', 'voltar', 'ajustes', 'voltar', 'deck/painel', 'deck/casa');
  assert.ok(m.x.memoria - antes < 6000, 'vaza memória: ' + (m.x.memoria - antes));
});
test('nada acende antes da confirmação; a luz então cresce a partir do ícone', async () => {
  const m = await criar(); m.ir('comodo/c1'); m.assentar(); m.tocar(LUZ2);
  let q = m.alvo(LUZ2); assert.equal(q.pendente, true); assert.match(q.texto, /Ligando…/);
  let passos = new Set();
  for (let k = 0; k < 300; k++) {
    m.avancar(20); q = m.alvo(LUZ2);
    if (controle(m, 'falso-luz-2', 'switch_led').confirmado !== true) assert.equal(q.luz, 0, 'acendeu sem confirmação'); else passos.add(q.luz);
    if (q.luz === 256) break;
  }
  assert.ok(passos.size > 6, 'acendeu de uma vez'); assert.equal(m.alvo(LUZ2).luz, 256);
  m.avancar(3000); m.cenario({ tipo: 'comando', comportamento: 'erro' }); m.tocar(LUZ2); for (let k = 0; k < 150; k++) { m.avancar(20); assert.equal(m.alvo(LUZ2).luz, 256); }
  assert.match(m.alvo(LUZ2).texto, /Não deu certo/);
});
test('campainha no meio de um arrasto: nada é enviado e a tela volta inteira', async () => {
  const m = await abrirLuz(), a = m.alvo('faixa/bright_value'), p = m.c.p[0], n = m.x.pedidos.comando;
  p.dedo(...noArco(a, 270), true); m.avancar(60); p.dedo(...noArco(a, 350), true); m.avancar(60);
  p.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(400); assert.equal(m.tela.tela, 'campainha');
  p.dedo(430, 240, true); m.avancar(100); p.dedo(430, 240, false); m.avancar(100); assert.equal(m.tela.tela, 'campainha', 'o dedo de antes não aperta Fechar');
  assert.equal(m.x.pedidos.comando, n);
  mudouFora(m, 'falso-luz-2', 'switch_led', true); m.avancar(200); conferir(m, 'campainha com mudança'); assert.equal(m.tela.tela, 'campainha');
  m.tocar('fechar'); m.assentar(); assert.equal(m.tela.tela, 'aparelho'); assert.equal(m.alvo('faixa/bright_value').valor, 50); conferir(m, 'de volta');
  // e no meio de um deslize de páginas (longe do toque anterior, para contar como outro)
  m.avancar(30000); m.c.toque(0, 470, 5); m.avancar(15000);
  m.ir('voltar', 'voltar'); m.assentar(); p.dedo(400, 150, true); m.avancar(40); p.dedo(250, 150, true); m.avancar(40); p.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(300);
  p.dedo(250, 150, false); m.avancar(100); m.tocar('fechar'); m.assentar(); conferir(m, 'depois do deslize'); assert.equal(m.tela.tela, 'inicio'); assert.ok(m.tela.alvos.every((x) => !x.parcial), 'página parada no meio');
});
test('a foto aparece inteira, sem corte nem distorção, e grande', async () => {
  const m = await criar(); m.cenario({ tipo: 'foto', comportamento: 'pronta_apos_ms', ms: 3000 }); m.cenario({ tipo: 'tocar', via: 'direto' });
  m.avancar(9000); m.assentar(); assert.equal(m.e.campainha.toque.foto.estado, 'pronta');
  const claro = (x, y) => cor(m, x, y).every((v) => v > 200);
  // os quatro cantos da ilustração (marcas claras a 14 de 640 px da borda), ampliada para 384 × 288
  for (const [x, y] of [[20, 10], [363, 10], [20, 278], [363, 278]]) assert.ok(claro(x, y), `canto ${x},${y}: ${cor(m, x, y)}`);
  let ini = 0, fim = 0; for (let x = 0; x < 480; x++) { const [r, g, b] = cor(m, x, 42); if (r > 240 && g > 200 && b < 140) { ini ||= x; fim = x; } }
  let ci = 0, cf = 0; for (let y = 0; y < 288; y++) { const [r, g, b] = cor(m, 336, y); if (r > 240 && g > 200 && b < 140) { ci ||= y; cf = y; } }
  assert.ok(Math.abs((fim - ini) - (cf - ci)) <= 3, `o sol tem de ser redondo: ${fim - ini} × ${cf - ci}`); assert.ok(fim - ini > 40);
});
test('repouso: escurece devagar; tocar no meio desiste', async () => {
  const m = await criar(); m.c.toque(0, 470, 5); let k = 0; while (!m.tela.animando && k++ < 700) m.avancar(100);
  m.avancar(100); assert.equal(m.tela.tela, 'inicio'); assert.equal(m.tela.repouso, false);
  m.c.toque(0, 470, 5); m.assentar(); assert.equal(m.tela.tela, 'inicio'); assert.ok(cor(m, 100, 75)[0] >= 16, 'ficou escuro'); conferir(m, 'desistiu de dormir');
  m.avancar(63000); assert.equal(m.tela.tela, 'repouso'); assert.deepEqual(cor(m, 5, 5), [0, 0, 0]);
});
test('reduzir animações e transições simples', async () => {
  const m = await criar(); m.c.p[0].intencao({ tipo: 'configurar_painel', reduzir_animacoes: true }); m.avancar(100);
  const parado = (onde) => assert.equal(m.tela.animando, false, onde + ' ainda anima');
  m.tocar('comodo/c1'); parado('abrir'); conferir(m, 'reduzido'); m.tocar(LUZ2); m.avancar(100); assert.equal(m.alvo(LUZ2).pendente, true);
  const q = medir(m, () => m.avancar(400)); assert.ok(q.quadros <= 4, 'espera parada: ' + q.quadros);
  for (let k = 0; k < 200 && m.alvo(LUZ2).luz === 0; k++) m.avancar(20); assert.equal(m.alvo(LUZ2).luz, 256, 'acende de uma vez');
  m.tocar('voltar'); m.c.arrastar(0, [400, 150], [150, 150]); parado('página'); assert.equal(m.tela.deck, 'painel', 'o gesto ainda troca de página');
  m.cenario({ tipo: 'tocar', via: 'direto' }); m.avancar(3000); const s = medir(m, () => m.avancar(900)); assert.ok(s.quadros <= 4, 'sino parado: ' + s.quadros); m.tocar('fechar');
  m.c.p[0].intencao({ tipo: 'configurar_painel', reduzir_animacoes: false, transicoes_simples: true }); m.avancar(100);
  m.tocar('deck/casa'); parado('troca simples'); m.tocar('comodo/c1'); parado('abrir simples');
  m.tocar(LUZ1); let viu = false; for (let k = 0; k < 200; k++) { m.avancar(20); const l = m.alvo(LUZ1).luz; viu ||= l > 0 && l < 256; } assert.ok(viu, 'efeitos pequenos continuam');
});
test('cor de destaque: troca na hora, sem mudar a tela, e pelos Ajustes', async () => {
  const m = await criar(); m.ir('comodo/c1'); m.assentar(); const a = m.alvo(LUZ1), p = [a.x + a.l - 20, a.y + a.a - 40], antes = m.textos;
  let [r, , b] = cor(m, ...p); assert.ok(r > 200 && b < 100, 'âmbar');
  m.c.p[0].intencao({ tipo: 'configurar_painel', destaque: 'violeta' }); m.avancar(100);
  [r, , b] = cor(m, ...p); assert.ok(b > 200 && r < 130, 'violeta'); assert.deepEqual(m.textos, antes); conferir(m, 'violeta');
  m.ir('voltar', 'ajustes', 'ajuste/painel', 'destaque'); m.avancar(100); assert.equal(m.e.painel_cfg.destaque, 'ambar');
});
test('cor e tom do branco: abas, trilhos e um envio por gesto', async () => {
  const m = await criar(); m.cenario({ tipo: 'casa', nome: 'sensores' }); m.avancar(45000); m.ir('comodo/c1', 'aparelho/tuya:falso-fita/switch_led/detalhes'); m.assentar();
  assert.ok(m.alvo('matiz/colour_data')); conferir(m, 'cor');
  const passa = (id, de, ate) => { const a = m.alvo(id), y = a.y + (a.a >> 1), n = m.x.pedidos.comando; for (let k = 0; k <= 10; k++) { m.c.p[0].dedo(Math.round(a.x + a.l * (de + (ate - de) * k / 10)), y, true); m.avancar(30); } assert.equal(m.x.pedidos.comando, n, id); m.c.p[0].dedo(Math.round(a.x + a.l * ate), y, false); m.avancar(4000); assert.equal(m.x.pedidos.comando, n + 1, id); };
  passa('matiz/colour_data', 0.2, 0.8); const luz = () => m.e.aparelhos.find((a) => a.id === 'tuya:falso-fita').luz; assert.ok(luz().h > 280 && luz().h < 330, 'h ' + luz().h);
  m.tocar('opcao/work_mode/white'); m.avancar(4000); m.assentar(); assert.equal(controle(m, 'falso-fita', 'work_mode').confirmado, 'white'); conferir(m, 'branco');
  passa('faixa/temp_value', 0.2, 0.9); assert.ok(m.tem('Frio')); m.tocar('nivel/100'); m.avancar(4000); assert.equal(m.alvo('faixa/bright_value').valor, 100);
});
test('nenhum cartão cortado nem vazio demais: de 1 a 9 cômodos por página cheia', async () => {
  for (const nome of ['padrao', 'grande', 'sensores', 'estranha']) {
    const m = await criar(); m.cenario({ tipo: 'casa', nome }); m.avancar(40000); m.c.toque(0, 470, 5);
    for (let k = 0; k < 3; k++) {
      m.assentar(); const cs = m.tela.alvos.filter((a) => a.id.startsWith('comodo/'));
      assert.ok(cs.length <= 4, 'mais de 4 cartões'); for (const c of cs) assert.ok(!c.parcial && c.a >= 64 && c.l >= 220, nome + ' ' + JSON.stringify(c));
      m.c.arrastar(0, [420, 160], [120, 160]);
    }
  }
});
test('área redesenhada: esperar, arrastar e tocar mexem só no que precisam', async () => {
  const m = await criar(); m.ir('comodo/c1'); m.assentar(); m.avancar(500);
  m.cenario({ tipo: 'comando', comportamento: 'aceita_mas_nao_executa' }); m.tocar(LUZ2); m.avancar(400);
  const e = medir(m, () => m.avancar(1000)); assert.ok(e.pior < 6000, 'espera: ' + JSON.stringify(e)); assert.ok(e.quadros <= 28, 'espera: ' + e.quadros);
  m.avancar(12000); m.tocar(LUZ1 + '/detalhes'); m.assentar(); m.avancar(500); const a = m.alvo('faixa/bright_value');
  m.c.p[0].dedo(...noArco(a, 270), true); m.avancar(100);
  const r = medir(m, () => { for (let g = 270; g < 360; g += 3) { m.c.p[0].dedo(...noArco(a, g), true); m.avancar(20); } }); assert.ok(r.media < 30000, 'arco: ' + JSON.stringify(r));
  m.c.p[0].dedo(...noArco(a, 360), false); m.avancar(3000);
});
test('toda letra do português existe em todas as fontes de texto', () => {
  const pasta = path.join(__dirname, '../../firmware/components/ui/fontes');
  const tem = (arq) => {
    const s = fs.readFileSync(path.join(pasta, arq), 'utf8'), r = new Set();
    const listas = Object.fromEntries([...s.matchAll(/unicode_list_(\d+)\[\] = \{([^}]*)\}/g)].map((k) => [k[1], k[2].split(',').map((v) => parseInt(v))]));
    for (const c of s.matchAll(/\.range_start = (\d+), \.range_length = (\d+)[\s\S]*?\.unicode_list = (NULL|unicode_list_(\d+))/g)) {
      if (c[4]) for (const d of listas[c[4]]) r.add(+c[1] + d); else for (let k = 0; k < +c[2]; k++) r.add(+c[1] + k);
    }
    return r;
  };
  for (const f of ['fonte_18.c', 'fonte_20.c', 'fonte_24.c', 'fonte_40.c']) { const t = tem(f); for (const l of 'áàâãéêíóôõúüçÁÀÂÃÉÊÍÓÔÕÚÜÇ°ºª–—…·%0123456789') assert.ok(t.has(l.codePointAt(0)), `${f} sem "${l}"`); }
  for (const f of ['numeros_72.c', 'numeros_112.c']) { const t = tem(f); for (const l of '0123456789:,-—°%') assert.ok(t.has(l.codePointAt(0)), `${f} sem "${l}"`); }
  const usados = [...fs.readFileSync(path.join(pasta, '../tema.h'), 'utf8').matchAll(/\\u([0-9A-F]{4})/g)].map((k) => parseInt(k[1], 16));
  for (const f of ['icones_24.c', 'icones_28.c', 'icones_44.c']) { const t = tem(f); for (const u of usados) assert.ok(t.has(u), `${f} sem o ícone ${u.toString(16)}`); }
});
