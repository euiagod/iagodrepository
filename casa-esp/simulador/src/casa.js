// Um painel, do jeito que a página, o Playwright e os testes em Node usam.
class Painel {
  static async criar(opcoes = {}, fabrica = globalThis.criarCasa) {
    const p = new Painel();
    p.m = await fabrica();
    p.m.ccall('casa_iniciar', null, ['string'], [JSON.stringify(opcoes)]);
    return p;
  }
  _json(f, ...a) { return JSON.parse(this.m.ccall(f, 'string', a.map(() => 'string'), a)); }
  tick(ms = 20) { this.m._casa_tick(ms); }
  dedo(x, y, apertado) { this.m._casa_dedo(x, y, apertado ? 1 : 0); }
  estado() { return this._json('casa_estado'); }
  tela() { return this._json('casa_tela'); }
  extra() { return this._json('casa_extra'); }
  zerarMedidas() { this.m._casa_zerar_medidas(); }
  intencao(i) { return this._json('casa_intencao', JSON.stringify({ v: 1, ...i })); }
  cenario(c) { return !!this.m.ccall('casa_cenario', 'number', ['string'], [JSON.stringify(c)]); }
  quadro() { const i = this.m._casa_quadro() >> 1; return this.m.HEAPU16.subarray(i, i + 480 * 320); }
  sair() { return { lan: this._json('casa_lan_sair'), nuvem: this._json('casa_nuvem_sair') }; }
  entrar({ lan, nuvem }) {
    for (const q of lan) this.m.ccall('casa_lan_entrar', null, ['string'], [JSON.stringify(q)]);
    for (const s of nuvem) this.m.ccall('casa_nuvem_entrar', null, ['string'], [s]);
  }
}
// Vários painéis andando juntos, com rede local e nuvem entre eles.
class Casa {
  constructor(paineis) { this.p = paineis; this.trafego = []; }
  static async criar(opcoes, fabrica) { return new Casa(await Promise.all(opcoes.map((o) => Painel.criar(o, fabrica)))); }
  trocar() {
    const s = this.p.map((x) => x.sair());
    s.forEach((q, i) => { for (const l of q.lan) this.trafego.push(l.texto); this.p.forEach((x, k) => { if (k !== i) x.entrar(q); }); });
    if (this.trafego.length > 5000) this.trafego.splice(0, 2500);
  }
  avancar(ms, passo = 20) {
    if (this.p.length === 1) { this.p[0].tick(ms); this.trocar(); return; }
    for (let f = ms; f > 0; f -= passo) { for (const x of this.p) x.tick(Math.min(passo, f)); this.trocar(); }
  }
  // Espera o que estiver se mexendo parar (o que não tem fim, como a campainha, não conta) e a tela nova aceitar toques.
  assentar(i = 0, limite = 1500) { for (let t = 0; t < limite; t += 40) { const { animando, guarda } = this.p[i].tela(); if (!animando && !guarda) break; this.avancar(40); } this.avancar(40); }
  toque(i, x, y, segurar = 60) { this.p[i].dedo(x, y, true); this.avancar(segurar); this.p[i].dedo(x, y, false); this.avancar(60); }
  arrastar(i, de, ate, passos = 12) {
    for (let k = 0; k <= passos; k++) { this.p[i].dedo(Math.round(de[0] + (ate[0] - de[0]) * k / passos), Math.round(de[1] + (ate[1] - de[1]) * k / passos), true); this.avancar(20); }
    this.avancar(60);
    this.p[i].dedo(ate[0], ate[1], false);
    this.avancar(60);
  }
}
if (typeof module !== 'undefined') module.exports = { Painel, Casa };
