// Um dedo de mentira para os testes: toca, rola, arrasta e confere a tela.
// Medidas do visual atual: alvo de 48 px para cima (os menores que 56 estão em
// PEQUENOS, e em docs/06), texto secundário de 14 px e principal de 16 px.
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
  onde() { return JSON.stringify(this.tela.alvos.map((q) => [q.id, q.x, q.y])); }
  assentar() { this.c.assentar(this.i); }
  // Listas rolam para cima; páginas de cartões passam para o lado (e voltam, na última).
  passar(k = 0) {
    const antes = this.onde();
    this.c.arrastar(this.i, [474, 235], [474, 115]); this.avancar(700);
    if (this.onde() === antes) { this.c.arrastar(this.i, [420, 160], [120, 160]); this.assentar(); }
    if (this.onde() === antes && !k) for (let q = 0; q < 4; q++) { this.c.arrastar(this.i, [120, 160], [420, 160]); this.assentar(); }
  }
  tocar(id) {  // rola até achar, como uma pessoa
    this.assentar();
    let a = this.alvo(id);
    for (let k = 0; k < 40 && (!a || a.parcial); k++) {
      const antes = this.onde();
      this.passar(k); a = this.alvo(id);
      if (this.onde() === antes) break;
    }
    assert.ok(a, `alvo ${id} não está em ${this.tela.tela}: ${this.tela.alvos.map((q) => q.id)}`);
    this.c.toque(this.i, a.x + (a.l >> 1), a.y + (a.a >> 1)); this.avancar(40);
  }
  ir(...ids) { for (const id of ids) this.tocar(id); }
}
const PERMITIDOS = /^[\n\x20-\x7E\u00A0-\u00FF\u2013\u2014\u2026]*$/;
const PEQUENOS = /^(deck\/|campainha$|ajustes$|cena\/|apagar_comodo$|voltar$|mais$|controle\/|.*\/detalhes$|nivel\/|cor\/|.*\/(menos|mais)$)/;
function conferir(m, onde, cortaNome = false) {
  m.assentar();
  const t = m.tela;
  const vis = t.alvos;
  assert.ok(vis.length > 0 || t.tela === 'repouso' || t.tela === 'configurar', onde + ': tela sem saída');
  for (const a of vis) {
    assert.ok(a.x >= 0 && a.y >= 0 && a.x + a.l <= 480 && a.y + a.a <= 320, `${onde}: ${a.id} fora da tela`);
    if (a.parcial) continue;
    const min = PEQUENOS.test(a.id) ? 48 : 56;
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
    assert.ok(s.fonte >= 14, `${onde}: letra pequena em "${s.t}"`);
    if (!cortaNome) assert.ok(!s.reticencias, `${onde}: texto cortado "${s.t}"`);
  }
}
module.exports = { criar, Mao, conferir };
