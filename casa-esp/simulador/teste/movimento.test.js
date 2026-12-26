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
const naColuna = (a, v) => [a.x + (a.l >> 1), Math.round(a.y + a.a * (1 - v / 100))];  // embaixo 0, em cima 100
const cor = (m, x, y) => { const v = m.c.p[m.i].quadro()[y * 480 + x]; return [(v >> 11) << 3, ((v >> 5) & 63) << 2, (v & 31) << 3]; };
// Quadros e área redesenhada durante uma ação.
const medir = (m, f) => { m.c.p[m.i].zerarMedidas(); f(); const q = m.x.medidas; return { quadros: q.quadros, media: q.quadros ? q.area_px / q.quadros : 0, pior: q.area_max_px }; };
const abrirLuz = async () => { const m = await criar(); m.ir('comodo/c1', LUZ1 + '/detalhes'); m.assentar(); return m; };

test('arrastar a coluna: o estado que chega no meio não puxa o valor nem cancela o dedo', async () => {
  const m = await abrirLuz(), a = m.alvo('faixa/bright_value'), n = m.x.pedidos.comando, p = m.c.p[0];
  p.dedo(...naColuna(a, 40), true); m.avancar(60);
  for (let g = 40; g <= 80; g += 2) {
    p.dedo(...naColuna(a, g), true); m.avancar(40);
    if (g === 48) mudouFora(m, 'falso-luz-1', 'bright_value', 100);          // o próprio valor, por outra pessoa
    if (g === 58) mudouFora(m, 'falso-luz-2', 'switch_led', true);           // outro aparelho
    if (g === 66) p.cenario({ tipo: 'aparelho', aparelho_id: 'falso-tomada-1', online: false });
    const v = m.alvo('faixa/bright_value');
    assert.equal(v.dedo, true, 'perdeu o dedo em ' + g);
    assert.ok(Math.abs(v.valor - g) < 3, `em ${g}% mostra ${v.valor}`);
    assert.ok(m.textos.includes(v.valor + '%'), 'o número acompanha');
  }
  assert.equal(m.x.pedidos.comando, n);
  p.dedo(...naColuna(a, 80), false); m.avancar(5000);
  assert.equal(m.x.pedidos.comando, n + 1); assert.ok(controle(m, 'falso-luz-1', 'bright_value').confirmado > 700);
});
test('soltar a coluna com erro: volta ao valor certo, sem fingir', async () => {
  const m = await abrirLuz(), a = m.alvo('faixa/bright_value'), p = m.c.p[0]; m.cenario({ tipo: 'comando', comportamento: 'erro' });
  p.dedo(...naColuna(a, 50), true); m.avancar(60); p.dedo(...naColuna(a, 90), true); m.avancar(60); p.dedo(...naColuna(a, 90), false); m.avancar(60);
  assert.ok(m.tem('Ajustando…')); m.avancar(3000); assert.equal(m.alvo('faixa/bright_value').valor, 50); assert.ok(m.tem('Não deu certo'));
});
test('entre as colunas nada muda a luz; mexer na luz apagada acende', async () => {
  const m = await abrirLuz(), a = m.alvo('faixa/bright_value'), p = m.c.p[0], n = m.x.pedidos.comando;
  m.c.toque(0, a.x + a.l + 6, a.y + a.a / 2); m.avancar(1000); assert.equal(m.x.pedidos.comando, n);
  m.tocar('controle/switch_led'); m.avancar(4000); assert.equal(controle(m, 'falso-luz-1', 'switch_led').confirmado, false);
  m.c.toque(0, ...naColuna(a, 90)); m.avancar(5000);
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
  const lugar = m.alvo('bloco/1-0').x; assert.equal(lugar, 245, 'a página não assentou no lugar');
  // um arrasto curto volta
  m.c.arrastar(0, [200, 150], [230, 150]); m.assentar(); assert.equal(m.tela.deck, 'painel'); assert.equal(m.alvo('bloco/1-0').x, lugar);
});
test('passagem de tela: não trava o toque, aguenta mudanças e não deixa restos', async () => {
  const m = await criar(); let a = m.alvo('comodo/c1');
  m.c.toque(0, a.x + 60, a.y + 60); mudouFora(m, 'falso-luz-2', 'switch_led', true); m.avancar(40);
  assert.equal(m.tela.tela, 'comodo'); assert.equal(m.tela.animando, true); assert.ok(!m.alvo('comodo/c2'), 'a tela que sai ainda responde');
  mudouFora(m, 'falso-luz-1', 'switch_led', false); m.avancar(80);
  a = m.alvo('voltar'); assert.ok(a, 'o alvo novo só aparece no fim'); m.c.toque(0, 28, 28); assert.equal(m.tela.tela, 'inicio', 'toque no meio da passagem');
  m.assentar(); conferir(m, 'depois de voltar'); assert.equal(m.tela.animando, false);
  for (let k = 0; k < 4; k++) m.ir('comodo/c1', 'voltar', 'ajustes', 'deck/painel', 'deck/casa');  // aquece
  const antes = m.x.memoria; for (let k = 0; k < 25; k++) m.ir('comodo/c1', LUZ1 + '/detalhes', 'voltar', 'voltar', 'ajustes', 'deck/painel', 'deck/casa');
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
  p.dedo(...naColuna(a, 50), true); m.avancar(60); p.dedo(...naColuna(a, 80), true); m.avancar(60);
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
  // na chegada, a foto ocupa a altura toda e o aviso fica por cima; a inteira é a da lista
  m.ir('fechar', 'campainha'); m.tocar(m.tela.alvos.find((k) => k.id.startsWith('toque/')).id); m.assentar(); assert.equal(m.tela.tela, 'foto');
  // os quatro cantos da ilustração (marcas claras a 14 de 640 px da borda), ampliada para 354 × 266
  for (const [x, y] of [[72, 63], [407, 63], [72, 310], [407, 310]]) assert.ok(claro(x, y), `canto ${x},${y}: ${cor(m, x, y)}`);
  let ini = 0, fim = 0; for (let x = 63; x < 417; x++) { const [r, g, b] = cor(m, x, 94); if (r > 240 && g > 200 && b < 140) { ini ||= x; fim = x; } }
  const cx = (ini + fim) >> 1; let ci = 0, cf = 0; for (let y = 54; y < 320; y++) { const [r, g, b] = cor(m, cx, y); if (r > 240 && g > 200 && b < 140) { ci ||= y; cf = y; } }
  assert.ok(Math.abs((fim - ini) - (cf - ci)) <= 3, `o sol tem de ser redondo: ${fim - ini} × ${cf - ci}`); assert.ok(fim - ini > 36, 'sol: ' + (fim - ini));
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
test('à noite o que está ligado fica mais escuro, na hora, e dá para desligar isso', async () => {
  const m = await criar(); m.ir('comodo/c1'); m.assentar(); const a = m.alvo(LUZ1), p = [a.x + 60, a.y + a.a - 12];
  assert.ok(cor(m, ...p)[0] > 230, 'de dia, claro');
  m.cenario({ tipo: 'hora', epoch_ms: Date.UTC(2026, 11, 27, 0, 30) }); m.avancar(20000); m.c.toque(0, 470, 5); m.assentar();  // 21h30 em Brasília
  const n = cor(m, ...p)[0]; assert.ok(n > 120 && n < 180, 'à noite: ' + n); conferir(m, 'noite');
  m.ir('voltar', 'ajustes', 'ajuste/painel', 'noite'); m.avancar(100); assert.equal(m.e.painel_cfg.noite, false);
  m.ir('voltar', 'deck/casa', 'comodo/c1'); m.assentar(); assert.ok(cor(m, ...p)[0] > 230, 'desligada');
});
test('cenas: um toque, só o que cada luz tem, com espera e falha à vista', async () => {
  const m = await criar(); m.ir('comodo/c1'); m.assentar(); const n = m.x.pedidos.comando;
  m.tocar('cena/cinema'); assert.equal(m.alvo('cena/cinema').pendente, true, 'não diz que está indo');
  m.avancar(12000); assert.equal(m.alvo('cena/cinema').pendente, false);
  for (const id of ['falso-luz-1', 'falso-luz-2']) { assert.equal(controle(m, id, 'switch_led').confirmado, true); assert.equal(m.e.aparelhos.find((a) => a.id === 'tuya:' + id).controles.find((c) => c.codigo === 'bright_value').confirmado, controle(m, 'falso-luz-1', 'bright_value').confirmado); }
  const gasto = m.x.pedidos.comando - n; assert.ok(gasto > 0 && gasto <= 6, 'pedidos: ' + gasto);
  m.tocar('cena/cinema'); m.avancar(3000); assert.equal(m.x.pedidos.comando - n, gasto, 'já estava assim: nada a mandar'); conferir(m, 'cena aplicada');
  m.cenario({ tipo: 'comando', comportamento: 'erro', aparelho_id: 'falso-luz-2' }); m.tocar('cena/claro');
  let viu = false; for (let k = 0; k < 150 && !viu; k++) { m.avancar(100); viu = m.tem('Cena Claro: 1 de 2 luzes. Faltou: Abajur.'); } assert.ok(viu, String(m.textos)); conferir(m, 'cena com falha');
  m.ir('voltar', 'comodo/c2'); m.assentar(); assert.ok(!m.tela.alvos.some((a) => a.id.startsWith('cena/')), 'cômodo sem lâmpada não oferece cena');
});
test('P15: sem cômodos, a Casa convida a criar um e a pôr aparelhos nele', async () => {
  const m = await criar(); assert.ok(!m.alvo('criar_comodo')); for (const c of ['c1', 'c2', 'c3']) m.c.p[0].intencao({ tipo: 'apagar_comodo', comodo_id: c });
  m.avancar(500); m.assentar(); conferir(m, 'sem cômodos'); m.ir('criar_comodo', 'nome/Sala'); m.assentar(); assert.equal(m.tela.tela, 'inicio');
  const s = m.tela.alvos.find((a) => a.id.startsWith('comodo/') && a.texto.startsWith('Sala')); m.ir(s.id, 'por_aparelhos'); conferir(m, 'pôr aparelhos'); m.tocar('aqui/tuya:falso-luz-1');
  m.tocar('voltar'); m.assentar(); assert.ok(m.tem('Luz da sala')); assert.equal(m.e.aparelhos.find((a) => a.id === 'tuya:falso-luz-1').comodo_id, s.id.slice(7));
});
test('cor e tom do branco: bolinhas, colunas e um envio por gesto', async () => {
  const m = await criar(); m.cenario({ tipo: 'casa', nome: 'sensores' }); m.avancar(45000); m.ir('comodo/c1', 'aparelho/tuya:falso-fita/switch_led/detalhes'); m.assentar(); conferir(m, 'cor');
  const passa = (id, de, ate) => { const a = m.alvo(id), n = m.x.pedidos.comando; for (let k = 0; k <= 10; k++) { m.c.p[0].dedo(...naColuna(a, de + (ate - de) * k / 10), true); m.avancar(30); } assert.equal(m.x.pedidos.comando, n, id); m.c.p[0].dedo(...naColuna(a, ate), false); m.avancar(4000); assert.equal(m.x.pedidos.comando, n + 1, id); m.assentar(); };
  const luz = () => m.e.aparelhos.find((a) => a.id === 'tuya:falso-fita').luz;
  m.tocar('cor/colour_data/280'); m.avancar(4000); assert.equal(luz().h, 280); passa('faixa/colour_data', 30, 60); assert.ok(Math.abs(luz().v - 60) < 4, 'v ' + luz().v); assert.equal(luz().h, 280);
  m.tocar('cor/colour_data/branco'); m.avancar(4000); m.assentar(); assert.equal(controle(m, 'falso-fita', 'work_mode').confirmado, 'white'); conferir(m, 'branco');
  passa('faixa/temp_value', 80, 20); assert.ok(m.tem('Frio')); passa('faixa/bright_value', 40, 90); assert.ok(m.alvo('faixa/bright_value').valor >= 88);
});
test('nenhum cartão cortado nem vazio demais: de 1 a 9 cômodos por página cheia', async () => {
  for (const nome of ['padrao', 'grande', 'sensores', 'estranha']) {
    const m = await criar(); m.cenario({ tipo: 'casa', nome }); m.avancar(40000); m.c.toque(0, 470, 5);
    for (let k = 0; k < 3; k++) {
      m.assentar(); const cs = m.tela.alvos.filter((a) => a.id.startsWith('comodo/'));
      assert.ok(cs.length <= 4, 'mais de 4 cartões'); for (const c of cs) assert.ok(!c.parcial && c.a >= 56 && c.l >= 220, nome + ' ' + JSON.stringify(c));
      m.c.arrastar(0, [420, 160], [120, 160]);
    }
  }
});
test('área redesenhada: esperar, arrastar e tocar mexem só no que precisam', async () => {
  const m = await criar(); m.ir('comodo/c1'); m.assentar(); m.avancar(500);
  m.cenario({ tipo: 'comando', comportamento: 'aceita_mas_nao_executa' }); m.tocar(LUZ2); m.avancar(400);
  const e = medir(m, () => m.avancar(1000)); assert.ok(e.pior < 6000, 'espera: ' + JSON.stringify(e)); assert.ok(e.quadros <= 28, 'espera: ' + e.quadros);
  m.avancar(12000); m.tocar(LUZ1 + '/detalhes'); m.assentar(); m.avancar(500); const a = m.alvo('faixa/bright_value');
  m.c.p[0].dedo(...naColuna(a, 50), true); m.avancar(100);
  const r = medir(m, () => { for (let g = 50; g < 80; g += 1) { m.c.p[0].dedo(...naColuna(a, g), true); m.avancar(20); } }); assert.ok(r.media < 30000, 'coluna: ' + JSON.stringify(r));
  m.c.p[0].dedo(...naColuna(a, 80), false); m.avancar(3000);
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
  for (const f of ['fonte_14.c', 'fonte_18.c', 'forte_16.c', 'forte_18.c', 'forte_28.c']) { const t = tem(f); for (const l of 'áàâãéêíóôõúüçÁÀÂÃÉÊÍÓÔÕÚÜÇ°ºª–—…·%0123456789') assert.ok(t.has(l.codePointAt(0)), `${f} sem "${l}"`); }
  for (const f of ['numeros_56.c', 'numeros_128.c']) { const t = tem(f); for (const l of '0123456789:,-—°%') assert.ok(t.has(l.codePointAt(0)), `${f} sem "${l}"`); }
  const usados = [...fs.readFileSync(path.join(pasta, '../tema.h'), 'utf8').matchAll(/\\U([0-9A-F]{8})/g)].map((k) => parseInt(k[1], 16));
  for (const f of ['icones_22.c', 'icones_28.c', 'icones_44.c']) { const t = tem(f); for (const u of usados) assert.ok(t.has(u), `${f} sem o ícone ${u.toString(16)}`); }
});
