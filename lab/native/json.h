#pragma once
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
namespace lab {
inline std::string quote(const std::string &s) {
  std::ostringstream o;
  o << '"';
  for (unsigned char c : s) {
    switch (c) {
    case '"':
      o << "\\\"";
      break;
    case '\\':
      o << "\\\\";
      break;
    case '\n':
      o << "\\n";
      break;
    case '\r':
      o << "\\r";
      break;
    case '\t':
      o << "\\t";
      break;
    default:
      if (c < 32)
        o << "\\u" << std::hex << std::setw(4) << std::setfill('0') << unsigned(c) << std::dec;
      else
        o << c;
    }
  }
  o << '"';
  return o.str();
}
struct Json {
  std::string s = "{";
  bool first = true;
  void raw(const std::string &k, const std::string &v) {
    if (!first)
      s += ",";
    first = false;
    s += quote(k) + ":" + v;
  }
  void str(const std::string &k, const std::string &v) { raw(k, quote(v)); }
  template <class T> void num(const std::string &k, T v) {
    std::ostringstream o;
    o << std::setprecision(12) << v;
    raw(k, o.str());
  }
  void flag(const std::string &k, bool v) { raw(k, v ? "true" : "false"); }
  std::string done() const { return s + "}"; }
};
inline std::string array(const std::vector<std::string> &a) {
  std::string s = "[";
  for (const auto &v : a) {
    if (s.size() > 1)
      s += ",";
    s += v;
  }
  return s + "]";
}
inline std::string hex(const uint8_t *p, size_t n) {
  std::ostringstream o;
  for (size_t i = 0; i < n; ++i)
    o << std::hex << std::setw(2) << std::setfill('0') << unsigned(p[i]);
  return o.str();
}
} // namespace lab
