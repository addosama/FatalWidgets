#ifndef FUTALITY_TEXT_FORMAT_H
#define FUTALITY_TEXT_FORMAT_H

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace utils {
inline constexpr std::string_view kFormatCode = "\xc2\xa7";
inline constexpr std::string_view kHexDigits  = "0123456789abcdef";

inline void AppendFormatCode(std::string& out, char code) {
  out.append(kFormatCode);
  out.push_back(code);
}

inline void AppendLegacyStyle(std::string& out, std::optional<uint32_t> rgb,
                              uint8_t flags) {
  AppendFormatCode(out, 'r');
  if (rgb) {
    constexpr std::array<uint32_t, 16> palette{
        0x000000, 0x0000aa, 0x00aa00, 0x00aaaa, 0xaa0000, 0xaa00aa,
        0xffaa00, 0xaaaaaa, 0x555555, 0x5555ff, 0x55ff55, 0x55ffff,
        0xff5555, 0xff55ff, 0xffff55, 0xffffff};
    size_t index = 0;
    while (index < palette.size() && palette[index] != (*rgb & 0xffffff))
      ++index;
    if (index < palette.size())
      AppendFormatCode(out, kHexDigits[index]);
    else {
      // Preserve modern RGB colors exactly using the legacy hex form.
      AppendFormatCode(out, 'x');
      for (int shift = 20; shift >= 0; shift -= 4)
        AppendFormatCode(out, kHexDigits[(*rgb >> shift) & 15]);
    }
  }
  constexpr std::string_view codes = "klmno";
  for (size_t i = 0; i < codes.size(); ++i)
    if (flags & (1 << i)) AppendFormatCode(out, codes[i]);
}

// pos points at x after a section sign; failure consumes nothing.
inline size_t ReadLegacyRgb(std::string_view text, size_t pos,
                            uint32_t& rgb) noexcept {
  constexpr size_t length = 1 + 6 * 3;
  if (pos >= text.size() || (text[pos] != 'x' && text[pos] != 'X') ||
      text.size() - pos < length)
    return pos;
  uint32_t result = 0;
  for (size_t i = 0; i < 6; ++i) {
    const size_t offset = pos + 1 + i * 3;
    if (text.substr(offset, 2) != kFormatCode) return pos;
    char digit = text[offset + 2];
    if (digit >= 'A' && digit <= 'F') digit += 'a' - 'A';
    const size_t value = kHexDigits.find(digit);
    if (value == std::string_view::npos) return pos;
    result = (result << 4) | static_cast<uint32_t>(value);
  }
  rgb = result;
  return pos + length;
}
}  // namespace utils

#endif  // FUTALITY_TEXT_FORMAT_H
