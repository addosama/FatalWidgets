//
// Created by addo6544 on 2026/10/21.
//

#ifndef FUTALITY_TEXT_INL
#define FUTALITY_TEXT_INL

namespace utils {
inline char ToUpper(char in) noexcept {
  if (in >= 'a' && in <= 'z') {
    return in - 32;
  }
  return in;
}

inline char ToLower(char in) noexcept {
  if (in >= 'A' && in <= 'Z') {
    return in + 32;
  }
  return in;
}

inline std::string& ToSingleLine(std::string& str) noexcept {
  std::erase_if(str, [](char c) { return c == '\n' || c == '\r'; });
  return str;
}

inline std::string& ToUpper(std::string& str) noexcept {
  for (char& c : str) {
    c = ToUpper(c);
  }
  return str;
}

inline std::string& ToLower(std::string& str) noexcept {
  for (char& c : str) {
    c = ToLower(c);
  }
  return str;
}
}  // namespace utils

#endif  // FUTALITY_TEXT_INL
