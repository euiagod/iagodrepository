// A página de verdade, no Chromium: abre do disco, sem rede, e responde ao dedo.
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { pathToFileURL } = require('node:url');
const { chromium } = require('playwright');
const PAGINA = pathToFileURL(path.join(__dirname, '../publicado/index.html')).href;
const FOTOS = path.join(__dirname, '../capturas');

test('T46: página sem rede, dedo, dois painéis e cenários', { timeout: 120000 }, async (t) => {
  const b = await chromium.launch(); t.after(() => b.close());
  const pg = await b.newPage({ viewport: { width: 1100, height: 1000 } });
  const pedidos = [], erros = [];
  pg.on('request', (r) => { if (r.url() !== PAGINA && !r.url().startsWith('data:') && !r.url().startsWith('blob:')) pedidos.push(r.url()); });
  pg.on('console', (m) => { if (m.type() === 'error') erros.push(m.text()); }); pg.on('pageerror', (e) => erros.push(e.message));
  await pg.goto(PAGINA); await pg.waitForFunction(() => window.casa?.pronto);
  await pg.evaluate(() => { casa.ritmo(0); casa.avancar(20000); });
  fs.mkdirSync(FOTOS, { recursive: true });
  let n = 0; const foto = async (nome) => pg.locator('#tela1').screenshot({ path: path.join(FOTOS, `${String(++n).padStart(2, '0')}-${nome}.png`) });
  const toca = (id) => pg.evaluate((id) => casa.tocar(id), id);
  const botao = async (aba, nome) => { await pg.getByRole('tab', { name: aba }).click(); await pg.getByRole('button', { name: nome }).click(); };
  await foto('inicio');
  // com o mouse de verdade, para provar as coordenadas da página
  const c = await pg.locator('#tela1').boundingBox(), a = await pg.evaluate(() => casa.tela().alvos.find((x) => x.id === 'comodo/c1'));
  const px = c.x + 8 + (a.x + a.l / 2) * (c.width - 16) / 480, py = c.y + 8 + (a.y + a.a / 2) * (c.height - 16) / 320;
  await pg.mouse.move(px, py); await pg.mouse.down(); await pg.mouse.up(); await pg.evaluate(() => { casa.avancar(100); casa.assentar(); });
  assert.equal(await pg.evaluate(() => casa.tela().tela), 'comodo'); await foto('comodo');
  await toca('aparelho/tuya:falso-luz-1/switch_led/detalhes'); await foto('aparelho'); await toca('voltar'); await toca('voltar');
  await toca('deck/painel'); await foto('deck'); await toca('deck/casa'); await toca('apagar_tudo'); await foto('dialogo'); await toca('dialogo_nao');
  await botao('Campainha', 'Tocar com foto'); await pg.evaluate(() => casa.avancar(9000));
  assert.equal(await pg.evaluate(() => casa.estado().campainha.toque.foto.estado), 'pronta'); await foto('campainha'); await toca('fechar'); await pg.evaluate(() => casa.avancar(5000));
  await botao('Campainha', 'Tocar sem foto (dormindo)'); await pg.evaluate(() => casa.avancar(47000)); await foto('sem-foto'); await toca('fechar');
  await toca('ajustes'); await foto('ajustes');
  for (const [k, id] of Object.entries({ casa: 'ajuste/casa', campainha: 'ajuste/campainha', decks: 'ajuste/decks' })) { await toca(id); await foto('ajuste-' + k); await toca('voltar'); }
  await toca('deck/casa'); await pg.evaluate(() => casa.avancar(70000)); assert.equal(await pg.evaluate(() => casa.tela().tela), 'repouso'); await foto('repouso');
  await pg.evaluate(() => { casa.toque(240, 160); casa.cenario({ tipo: 'casa', nome: 'sensores' }); casa.avancar(45000); casa.intencao({ tipo: 'definir_sensor', comodo_id: 'c1', aparelho_id: 'tuya:falso-termometro' }); casa.intencao({ tipo: 'buscar_cidade', nome: 'Cidade Falsa' }); casa.avancar(500); });
  await foto('cidades'); await toca('cidade/0'); await pg.evaluate(() => casa.avancar(1000)); await toca('voltar'); await foto('inicio-temperatura');
  await toca('comodo/c1'); await foto('comodo-sensor'); await pg.evaluate(() => casa.arrastar([420, 160], [120, 160])); await foto('comodo-pagina-2'); await toca('aparelho/tuya:falso-fita/switch_led/detalhes'); await foto('fita-cor'); await toca('cor/colour_data/branco'); await pg.evaluate(() => casa.avancar(4000)); await foto('fita-branco'); await toca('voltar'); await toca('voltar'); await toca('deck/painel'); await foto('deck-clima');
  await botao('Conexão', 'Chave vencida'); await pg.evaluate(() => casa.avancar(20000)); await foto('chave');
  await botao('Painéis', 'Dois em sincronia'); await pg.waitForFunction(() => casa.pronto && document.querySelectorAll('canvas').length === 2);
  await pg.evaluate(() => { casa.avancar(25000); casa.cenario({ tipo: 'tocar', via: 'direto' }); casa.avancar(9000); });
  for (const i of [0, 1]) assert.equal(await pg.evaluate((i) => casa.tela(i).tela, i), 'campainha');
  await pg.screenshot({ path: path.join(FOTOS, 'pagina-dois.png'), fullPage: true });
  await botao('Painéis', 'Primeira vez'); await pg.waitForFunction(() => casa.pronto && document.querySelectorAll('canvas').length === 1);
  await pg.evaluate(() => { casa.avancar(1000); if (casa.tela().alvos.some((a) => a.id === 'abrir_portal')) casa.tocar('abrir_portal'); }); await foto('portal');
  await pg.evaluate(() => { casa.cenario({ tipo: 'portal_enviar', resultado: 'chave_recusada' }); casa.avancar(15000); }); await foto('portal-erro');
  // andando sozinho, em tempo real
  await pg.evaluate(() => casa.ritmo(1)); const t0 = await pg.evaluate(() => casa.extra().agora_ms); await pg.waitForTimeout(1000);
  assert.ok(await pg.evaluate(() => casa.extra().agora_ms) - t0 > 300);
  assert.deepEqual(pedidos, []); assert.deepEqual(erros, []);
});
