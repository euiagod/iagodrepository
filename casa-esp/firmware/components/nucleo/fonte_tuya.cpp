#include "fonte_tuya.h"

namespace casa {
using tuya::Falha;
void FonteTuya::modelo(const std::string& x, std::function<void(Modelo)> cb) {
  PedidoHttp r;
  r.url = tuya::url_modelo(reg_.rest, x);
  chamar_(std::move(r), [cb = std::move(cb)](const tuya::Envelope& e) {
    Modelo m;
    if (tuya::ler_modelo(e, m.controles)) m.situacao = Modelo::Veio;
    // O servidor respondeu e não serve: não insistir. Rede ou limite: fica para depois.
    else m.situacao = e.falha == Falha::Recusada || e.ok() ? Modelo::NaoTem : Modelo::Depois;
    cb(std::move(m));
  });
}
void FonteTuya::detalhe(const std::string& x, Prioridade prio, std::function<void(Detalhe)> cb) {
  PedidoHttp r;
  r.url = tuya::url_detalhe(reg_.rest, x);
  r.prioridade = prio;
  chamar_(std::move(r), [cb = std::move(cb)](const tuya::Envelope& e) {
    tuya::Detalhe t;
    Detalhe d;
    d.veio = tuya::ler_detalhe(e, t);
    d.existe = t.existe;
    d.online = t.online;
    d.valores = std::move(t.propriedades);
    d.quando_ms = e.t;
    cb(std::move(d));
  });
}
void FonteTuya::comandar(const std::string& x, const std::string& cod, const Valor& v, std::function<void(Envio)> cb) {
  PedidoHttp r;
  r.post = true;
  r.url = tuya::url_comando(reg_.rest, x);
  r.corpo = tuya::corpo_comando(cod, v);
  r.prioridade = Prioridade::Comando;
  chamar_(std::move(r), [cb = std::move(cb)](const tuya::Envelope& e) {
    cb(e.ok() ? Envio::Aceito
       : e.falha == Falha::NaoSaiu || e.falha == Falha::Limite || e.falha == Falha::Chave ? Envio::Recusado
                                                                                            : Envio::Erro);
  });
}
}  // namespace casa
