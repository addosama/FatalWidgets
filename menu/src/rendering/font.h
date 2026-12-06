//
// Created by addo6544 on 2026/10/20.
//

#ifndef FUTALITY_FONT_H
#define FUTALITY_FONT_H

#include <vector>

#include "imgui.h"
#include "utils/random.h"
#include "utils/render_utils.h"
#include "utils/text.h"
#include "utils/text_format.h"

namespace ft::fonts {
struct ClientFont {
  ImFont* font_;
  float   scale_multiplier_;

  operator ImFont*() const noexcept { return font_; }

  void Push(float size = 0) const noexcept {
    ImGui::PushFont(font_, size * scale_multiplier_);
  }

  ClientFont(const char* font_bin, float scale_multiplier,
             const ImWchar* glyph_ranges)
      : font_(ImGui::GetIO().Fonts->AddFontFromMemoryCompressedBase85TTF(
            font_bin, 0, nullptr, glyph_ranges)),
        scale_multiplier_(scale_multiplier) {}
};

class CFontRenderer {
 public:
  constexpr static std::string_view format_code_ = "\xC2\xA7";

  constexpr static ImU32 GetShadowColor(ImU32 color) noexcept {
    return (color & 16579836) >> 2 | color & -16777216;
  }

 private:
  constexpr static void WriteFormat(char code, ImU32 default_color,
                                    ImU32&   color_out,
                                    uint8_t& flag_out) noexcept {
    code = utils::ToLower(code);
#define WriteColor(c, col) \
  case c:                  \
    color_out = col;       \
    flag_out  = 0;         \
    break;
#define WriteFlag(c, off) \
  case c:                 \
    flag_out |= 1 << off; \
    break;
    switch (code) {
    WriteColor('0', 0xFF000000)      // Black
        WriteColor('1', 0xFFAA0000)  // Dark Blue
        WriteColor('2', 0xFF00AA00)  // Dark Green
        WriteColor('3', 0xFFAAAA00)  // Dark Aqua
        WriteColor('4', 0xFF0000AA)  // Dark Red
        WriteColor('5', 0xFFAA00AA)  // Dark Purple
        WriteColor('6', 0xFF00AAFF)  // Gold
        WriteColor('7', 0xFFAAAAAA)  // Gray
        WriteColor('8', 0xFF555555)  // Dark Gray
        WriteColor('9', 0xFFFF5555)  // Blue
        WriteColor('a', 0xFF55FF55)  // Green
        WriteColor('b', 0xFFFFFF55)  // Aqua
        WriteColor('c', 0xFF5555FF)  // Red
        WriteColor('d', 0xFFFF55FF)  // Light Purple
        WriteColor('e', 0xFF55FFFF)  // Yellow
        WriteColor('f', 0xFFFFFFFF)  // White

        WriteFlag('k', 0)  // Obfuscated
        WriteFlag('l', 1)  // Bold
        WriteFlag('m', 2)  // Strikethrough
        WriteFlag('n', 3)  // Underline
        WriteFlag('o', 4)  // Italic

        case 'r':  // Reset
      color_out = default_color;
      flag_out  = 0;
      break;
      default:
        break;
    }
#undef WriteFlag
#undef WriteColor
  }

  static size_t ReadFormat(std::string_view text, size_t pos,
                           ImU32 default_color, ImU32& color,
                           uint8_t& flags) noexcept {
    uint32_t     rgb  = 0;
    const size_t next = utils::ReadLegacyRgb(text, pos, rgb);
    if (next != pos) {
      color = IM_COL32((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255,
                       (default_color >> 24) & 255);
      flags = 0;
      return next;
    }
    WriteFormat(text[pos], default_color, color, flags);
    return pos + 1;
  }

  constexpr static float GetShadowOffset(float font_size) noexcept {
    return std::round(font_size / 18.0f);
  }

  ClientFont* regular_font_;
  ClientFont* bold_font_;

  static void DrawSingleLine(ImDrawList* dl, ImVec2& pos, ImU32 color,
                             uint8_t flags, std::string_view text,
                             bool shadow) noexcept {
    const ImVec2 text_size = ImGui::CalcTextSize(text.cbegin(), text.cend());
    color                  = ImGui::GetColorU32(color);
    if (flags & 0b1)  // Obfuscated
    {
      std::string obfuscated_text(text.size(), '\0');
      for (char& c : obfuscated_text) {
        c = utils::RandomChar(33, 126);
      }
      flags &= ~0b1;
      int    text_vtx_begin = dl->VtxBuffer.Size;
      ImVec2 orig_pos       = pos;
      DrawSingleLine(dl, pos, color, flags, obfuscated_text, shadow);
      utils::StretchVertices(dl, text_vtx_begin, dl->VtxBuffer.Size, orig_pos,
                             pos + ImVec2(0, text_size.y), orig_pos,
                             orig_pos + text_size);
    } else {
      if (shadow) {
        ImVec2 shadow_pos = pos + ImVec2(1, 1) * GetShadowOffset(text_size.y);
        DrawSingleLine(dl, shadow_pos, GetShadowColor(color), flags, text,
                       false);
      }
      int vtx_begin = dl->VtxBuffer.Size;
      dl->AddText(pos, color, text.cbegin(), text.cend());
      if (flags & 0b10000) {
        float  offset = text_size.y * 0.25f;
        ImVec2 lt     = pos + ImVec2(offset, 0);
        ImVec2 lb     = pos + ImVec2(0, text_size.y);
        utils::TransformVertices(
            dl, vtx_begin, dl->VtxBuffer.Size, pos, pos + text_size, lt,
            lt + ImVec2(text_size.x, 0), lb + ImVec2(text_size.x, 0), lb);
      }
      if (flags & 0b100)  // Strikethrough
      {
        utils::DrawStrikethrough(dl, pos, text_size.x, color, text_size.y);
      }
      if (flags & 0b1000)  // Underline
      {
        utils::DrawUnderline(dl, pos, text_size.x, color, text_size.y);
      }
      pos.x += text_size.x;
    }
  }

  void DrawFormatPart(ImDrawList* dl, const ImVec2& pos_in,
                      ImVec2& pos_offseted, ImU32 color, uint8_t flags,
                      std::string_view text, float size,
                      bool shadow) const noexcept {
    if (flags & 0b10)
      bold_font_->Push(size);
    else
      regular_font_->Push(size);

    size_t last_line_begin = 0;
    size_t line_begin      = 0;
    while ((line_begin = text.find('\n', line_begin)) !=
           std::string_view::npos) {
      if (const auto last_line_text =
              text.substr(last_line_begin, line_begin - last_line_begin);
          !last_line_text.empty()) {
        DrawSingleLine(dl, pos_offseted, color, flags, last_line_text, shadow);
      }
      pos_offseted.x = pos_in.x;
      pos_offseted.y += ImGui::GetTextLineHeight();
      line_begin += 1;
      last_line_begin = line_begin;
    }

    if (const auto last_text = text.substr(last_line_begin);
        !last_text.empty()) {
      DrawSingleLine(dl, pos_offseted, color, flags, last_text, shadow);
    }

    ImGui::PopFont();
  }

 public:
  void DrawFormattedText(ImDrawList* dl, const ImVec2& pos, ImU32 color,
                         std::string_view text, float size,
                         bool shadow = false) const noexcept {
    ImVec2  render_pos    = pos;
    ImU32   current_color = color;
    uint8_t current_flags = 0;

    size_t last_part_begin = 0;
    size_t part_begin      = 0;
    while ((part_begin = text.find(format_code_, part_begin)) !=
           std::string_view::npos) {
      DrawFormatPart(dl, pos, render_pos, current_color, current_flags,
                     text.substr(last_part_begin, part_begin - last_part_begin),
                     size, shadow);

      const size_t format_pos = part_begin + format_code_.size();
      if (format_pos >= text.size()) break;
      last_part_begin =
          ReadFormat(text, format_pos, color, current_color, current_flags);
      part_begin = last_part_begin;
    }

    if (part_begin == std::string_view::npos) {
      DrawFormatPart(dl, pos, render_pos, current_color, current_flags,
                     text.substr(last_part_begin), size, shadow);
    }
  }

  ImVec2 GetFormattedTextSize(std::string_view text,
                              float            size = 0) const noexcept {
    ImVec2 result{};
    float  line_width = 0.0f;

    ImU32   current_color = 0;
    uint8_t current_flags = 0;

    size_t last_part_begin = 0;
    size_t part_begin      = 0;
    size_t line_count      = 1;

    auto measure_part = [&](std::string_view part) {
      ClientFont* font = (current_flags & 0b10) ? bold_font_ : regular_font_;

      font->Push(size);

      size_t line_begin = 0;
      size_t newline_pos;

      while ((newline_pos = part.find('\n', line_begin)) !=
             std::string_view::npos) {
        const auto line = part.substr(line_begin, newline_pos - line_begin);

        if (!line.empty()) {
          line_width +=
              ImGui::CalcTextSize(line.data(), line.data() + line.size()).x;
        }

        result.x   = ImMax(result.x, line_width);
        line_width = 0.0f;

        ++line_count;
        line_begin = newline_pos + 1;
      }

      const auto last_line = part.substr(line_begin);

      if (!last_line.empty()) {
        line_width += ImGui::CalcTextSize(last_line.data(),
                                          last_line.data() + last_line.size())
                          .x;
      }

      ImGui::PopFont();
    };

    while ((part_begin = text.find(format_code_, part_begin)) !=
           std::string_view::npos) {
      measure_part(text.substr(last_part_begin, part_begin - last_part_begin));

      const size_t format_pos = part_begin + format_code_.size();

      // 与 DrawFormattedText 一致：末尾单独的 § 不绘制。
      if (format_pos >= text.size()) {
        last_part_begin = text.size();
        break;
      }

      last_part_begin =
          ReadFormat(text, format_pos, 0, current_color, current_flags);
      part_begin = last_part_begin;
    }

    if (last_part_begin < text.size())
      measure_part(text.substr(last_part_begin));

    result.x = ImMax(result.x, line_width);
    result.y = static_cast<float>(line_count) * ImGui::GetTextLineHeight();

    return result;
  }

  void DrawText(ImDrawList* dl, const ImVec2& pos, ImU32 color,
                std::string_view text, float size, bool shadow = false,
                bool bold = false) const noexcept {
    color = ImGui::GetColorU32(color);
    (bold ? bold_font_ : regular_font_)->Push(size);
    if (shadow) {
      float shadow_offset = GetShadowOffset(ImGui::GetFontSize());
      dl->AddText(pos + ImVec2(shadow_offset, shadow_offset),
                  GetShadowColor(color), text.cbegin(), text.cend());
    }
    dl->AddText(pos, color, text.cbegin(), text.cend());
    ImGui::PopFont();
  }

  ClientFont* GetRegularFont() const noexcept { return regular_font_; }

  ClientFont* GetBoldFont() const noexcept { return bold_font_; }

  CFontRenderer(ClientFont* regular_font, ClientFont* bold_font)
      : regular_font_(regular_font), bold_font_(bold_font) {}
};
}  // namespace ft::fonts

#endif  // FUTALITY_FONT_H
