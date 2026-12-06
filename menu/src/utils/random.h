//
// Created by addo6544 on 2026/10/14.
//

#ifndef FUTALITY_RANDOM_INL
#define FUTALITY_RANDOM_INL

#include <random>
#include <string>

namespace utils {
inline std::mt19937& GetRandomEngine() noexcept {
  thread_local std::mt19937 rng{std::random_device{}()};
  return rng;
}

inline bool RandomBoolean(float chance) noexcept {
  std::uniform_int_distribution<int8_t> dist(0, 100);
  return dist(GetRandomEngine()) <= static_cast<int>(chance * 100);
}

inline char RandomChar(char begin, char end) noexcept {
  std::uniform_int_distribution<int8_t> dist(begin, end);

  return dist(GetRandomEngine());
}

inline std::string RandomString(uint32_t length,
                                bool     numbers = false) noexcept {
  std::string chars = std::string();
  chars.append(
      "abcdefghijklmnopqrstuvwxyz"
      "ABCDEFGHIJKLMNOPQRSTUVWXYZ");
  if (numbers) chars.append("0123456789");

  std::uniform_int_distribution<std::size_t> dist(0, chars.size() - 1);

  std::string result(length, '\0');

  for (char& c : result) c = chars[dist(GetRandomEngine())];

  return result;
}
}  // namespace utils

#endif  // FUTALITY_RANDOM_INL
