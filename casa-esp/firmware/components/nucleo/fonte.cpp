#include "fonte.h"

namespace casa {
std::string com_fonte(const std::string& p, const std::string& cru) { return cru.empty() ? "" : p + ":" + cru; }
std::string fonte_de(const std::string& id) {
  size_t i = id.find(':');
  return i == std::string::npos ? "" : id.substr(0, i);
}
std::string cru_de(const std::string& id) {
  size_t i = id.find(':');
  return i == std::string::npos ? id : id.substr(i + 1);
}
}  // namespace casa
