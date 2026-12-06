//
// Created by addo6544 on 2026/10/20.
//

#ifndef FUTALITY_RENDER_UTILS_INL
#define FUTALITY_RENDER_UTILS_INL

#include <cmath>

#include "im_anim.h"
#include "imgui.h"
#include "imgui_internal.h"

namespace utils {
inline void VtxColorGradient(ImDrawList* dl, int begin, int end, ImDrawVert lt,
                             ImDrawVert rt, ImDrawVert lb, ImDrawVert rb,
                             bool re_alpha = false) {
  const float width  = rt.pos.x - lt.pos.x;
  const float height = lb.pos.y - lt.pos.y;

  if (width == 0.0f || height == 0.0f) return;

  const float invWidth  = 1.0f / width;
  const float invHeight = 1.0f / height;

  const ImU32 cLT = lt.col;
  const ImU32 cRT = rt.col;
  const ImU32 cLB = lb.col;
  const ImU32 cRB = rb.col;

  for (int i = begin; i < end; ++i) {
    ImDrawVert& v = dl->VtxBuffer[i];

    const float tx = ImClamp((v.pos.x - lt.pos.x) * invWidth, 0.0f, 1.0f);

    const float ty = ImClamp((v.pos.y - lt.pos.y) * invHeight, 0.0f, 1.0f);

    const ImVec4 colorLT = ImGui::ColorConvertU32ToFloat4(cLT);
    const ImVec4 colorRT = ImGui::ColorConvertU32ToFloat4(cRT);
    const ImVec4 colorLB = ImGui::ColorConvertU32ToFloat4(cLB);
    const ImVec4 colorRB = ImGui::ColorConvertU32ToFloat4(cRB);

    const ImVec4 top    = ImLerp(colorLT, colorRT, tx);
    const ImVec4 bottom = ImLerp(colorLB, colorRB, tx);
    const ImVec4 color  = ImLerp(top, bottom, ty);

    if (re_alpha)
      v.col = ImGui::ColorConvertFloat4ToU32(color);
    else {
      ImU32 out;
      out = ((ImU32)IM_F32_TO_INT8_SAT(color.x)) << IM_COL32_R_SHIFT;
      out |= ((ImU32)IM_F32_TO_INT8_SAT(color.y)) << IM_COL32_G_SHIFT;
      out |= ((ImU32)IM_F32_TO_INT8_SAT(color.z)) << IM_COL32_B_SHIFT;
      out |= v.col & IM_COL32_A_MASK;
      v.col = out;
    }
  }
}

inline void DrawUnderline(ImDrawList* dl, ImVec2 pos, float width, ImU32 color,
                          float font_size = 0.0f) noexcept {
  if (width <= 0.0f) return;

  if (font_size <= 0.0f) font_size = ImGui::GetFontSize();

  const ImFontBaked* font = ImGui::GetFont()->GetFontBaked(font_size);

  const float thickness = std::max(1.0f, std::round(font_size * 0.06f));

  // pos.y + Ascent 是基线；Descent 通常为负值。
  const float baseline = pos.y + font->Ascent;
  const float y        = baseline - font->Descent * 0.5f;

  dl->AddRectFilled(ImVec2(pos.x, y), ImVec2(pos.x + width, y + thickness),
                    color);
}

inline void DrawStrikethrough(ImDrawList* dl, ImVec2 pos, float width,
                              ImU32 color, float font_size = 0.0f) noexcept {
  if (width <= 0.0f) return;

  if (font_size <= 0.0f) font_size = ImGui::GetFontSize();

  const ImFontBaked* font = ImGui::GetFont()->GetFontBaked(font_size);

  const float thickness = std::max(1.0f, std::round(font_size * 0.06f));
  const float baseline  = pos.y + font->Ascent;
  const float y         = std::round(baseline - font->Ascent * 0.35f);

  dl->AddRectFilled(ImVec2(pos.x, y), ImVec2(pos.x + width, y + thickness),
                    color);
}

inline void DrawFatalityTitle(ImGuiID anim_id, ImDrawList* dl,
                              const ImVec2& pos, std::string_view text,
                              float offset, ImU32 main_color = 0xFFFFFFFF,
                              ImU32 color_a = 0xFF5A05EB,
                              ImU32 color_b = 0xFFF03246) noexcept {
  float anim_progress = iam_tween_float(
      anim_id, ImGui::GetID(0), 1, 0.65f, iam_ease_bezier(.25, .46, .45, .94),
      iam_policy_crossfade, ImGui::GetIO().DeltaTime);
  if (anim_progress == 1) {
    anim_progress = iam_tween_float(anim_id, ImGui::GetID(0), 0, 0,
                                    iam_ease_preset(iam_ease_linear),
                                    iam_policy_cut, ImGui::GetIO().DeltaTime);
  }

  // CSS keyframes:
  //   0%   : none
  //   25%  : A(-1,-1), B(+1,+1)
  //   50%  : A(+1,-1), B(-1,+1)
  //   75%  : A(-1,+1), B(+1,-1)
  //   100% : A(+1,+1), B(-1,-1)

  struct ShadowOffset {
    float ax, ay;
    float bx, by;
  };

  constexpr ShadowOffset keyframes[] = {
      {0.0f, 0.0f, 0.0f, 0.0f},    // 0%
      {-1.0f, -1.0f, 1.0f, 1.0f},  // 25%
      {1.0f, -1.0f, -1.0f, 1.0f},  // 50%
      {-1.0f, 1.0f, 1.0f, -1.0f},  // 75%
      {1.0f, 1.0f, -1.0f, -1.0f}   // 100%
  };

  const float t     = std::clamp(anim_progress, 0.0f, 1.0f) * 4.0f;
  const int   frame = std::min(static_cast<int>(t), 3);
  const float f     = t - static_cast<float>(frame);

  const auto lerp = [f](float a, float b) noexcept { return a + (b - a) * f; };

  const auto& k0 = keyframes[frame];
  const auto& k1 = keyframes[frame + 1];

  const float ax = lerp(k0.ax, k1.ax) * offset;
  const float ay = lerp(k0.ay, k1.ay) * offset;
  const float bx = lerp(k0.bx, k1.bx) * offset;
  const float by = lerp(k0.by, k1.by) * offset;

  const auto draw_text = [&](ImVec2 p, ImU32 color) noexcept {
    dl->AddText(p, color, text.data(), text.data() + text.size());
  };

  // 0% 对应无阴影
  if (anim_progress > 0.0f) {
    draw_text(ImVec2(pos.x + ax, pos.y + ay), color_a);
    draw_text(ImVec2(pos.x + bx, pos.y + by), color_b);
  }

  draw_text(pos, main_color);
}

inline void HQRoundedRectFilled(ImDrawList* dl, const ImVec2& p_min,
                                const ImVec2& p_max, ImU32 col,
                                float       rounding = 0,
                                ImDrawFlags flags    = 0) noexcept {
  // todo
  // if (rounding == 0) return dl->AddRectFilled(p_min, p_max, col, 0, flags);

  // ImVec2 min  = ImMin(p_min, p_max);
  // ImVec2 max  = ImMax(p_min, p_max);
  // ImVec2 size = p_max - p_min;
  return dl->AddRectFilled(p_min, p_max, col, rounding, flags);
}

inline void DbgRectLastItem(ImDrawList* dl, ImU32 color) noexcept {
  dl->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), color);
}

inline void StretchVertices(ImDrawList* draw_list, int vtx_begin, int vtx_end,
                            const ImVec2& src_min, const ImVec2& src_max,
                            const ImVec2& dst_min,
                            const ImVec2& dst_max) noexcept {
  const ImVec2 src_size = src_max - src_min;
  const ImVec2 dst_size = dst_max - dst_min;

  if (src_size.x == 0.0f || src_size.y == 0.0f) return;

  const ImVec2 scale = {dst_size.x / src_size.x, dst_size.y / src_size.y};

  for (int i = vtx_begin; i < vtx_end; ++i) {
    ImDrawVert& vtx = draw_list->VtxBuffer[i];

    vtx.pos = {dst_min.x + (vtx.pos.x - src_min.x) * scale.x,
               dst_min.y + (vtx.pos.y - src_min.y) * scale.y};
  }
}

inline void TransformVertices(ImDrawList* dl, int begin, int end,
                              const ImVec2& region_min,
                              const ImVec2& region_max, const ImVec2& lt,
                              const ImVec2& rt, const ImVec2& rb,
                              const ImVec2& lb) noexcept {
  if (ImMax(begin, end) > dl->VtxBuffer.size()) return;
  for (int i = begin; i < end; ++i) {
    ImDrawVert&   vert  = dl->VtxBuffer[i];
    const ImVec2& point = vert.pos;

    // ------------------------------------------------------------
    // 1. 首先判断 point 是否在原始 ImGui 区域内
    // ------------------------------------------------------------

    if (point.x < region_min.x || point.x > region_max.x ||
        point.y < region_min.y || point.y > region_max.y) {
      // 不在区域内：完全不变换
      continue;
    }

    // ------------------------------------------------------------
    // 2. 原始矩形 -> UV
    // ------------------------------------------------------------

    const float width  = region_max.x - region_min.x;
    const float height = region_max.y - region_min.y;

    if (std::abs(width) < 1e-6f || std::abs(height) < 1e-6f) {
      continue;
    }

    const float u = (point.x - region_min.x) / width;

    const float v = (point.y - region_min.y) / height;

    // ------------------------------------------------------------
    // 3. UV -> 透视后的四边形
    //
    //       p0 -------- p1
    //       |            |
    //       |            |
    //       p3 -------- p2
    //
    // 这里不能使用普通 bilinear interpolation，
    // 而是使用 Homography。
    // ------------------------------------------------------------

    const float dx1 = rt.x - rb.x;
    const float dx2 = lb.x - rb.x;
    const float dx3 = lt.x - rt.x + rb.x - lb.x;

    const float dy1 = rt.y - rb.y;
    const float dy2 = lb.y - rb.y;
    const float dy3 = lt.y - rt.y + rb.y - lb.y;

    const float denominator = dx1 * dy2 - dx2 * dy1;

    float g = 0.0f;
    float h = 0.0f;

    if (std::abs(dx3) > 1e-6f || std::abs(dy3) > 1e-6f) {
      if (std::abs(denominator) < 1e-6f) {
        continue;
      }

      g = (dx3 * dy2 - dx2 * dy3) / denominator;

      h = (dx1 * dy3 - dx3 * dy1) / denominator;
    }

    const float a = rt.x - lt.x + g * rt.x;

    const float b = lb.x - lt.x + h * lb.x;

    const float c = lt.x;

    const float d = rt.y - lt.y + g * rt.y;

    const float e = lb.y - lt.y + h * lb.y;

    const float f = lt.y;

    // ------------------------------------------------------------
    // 4. 直接根据 UV 计算变换后的屏幕坐标
    //
    // x = (a*u + b*v + c) / (g*u + h*v + 1)
    // y = (d*u + e*v + f) / (g*u + h*v + 1)
    // ------------------------------------------------------------

    const float denominator2 = g * u + h * v + 1.0f;

    if (std::abs(denominator2) < 1e-6f) {
      continue;
    }

    const ImVec2 result = {(a * u + b * v + c) / denominator2,
                           (d * u + e * v + f) / denominator2};

    vert.pos = result;
  }
}

}  // namespace utils

namespace utils {
class InjectAnimation {
  static constexpr const char* text_l_ = "F";
  static constexpr const char* text_r_ = "UTALITY";

  ImFont* font_;
  float   size_;
  bool    finished_ = false;

  float GetAlpha(bool finished, float dur = 0.3f,
                 int policy = iam_policy_crossfade) const noexcept {
    return iam_tween_float(
        ImGui::GetID(this), ImGui::GetID(1), finished ? 0 : 1, dur,
        iam_ease_preset(iam_ease_out_cubic), policy, ImGui::GetIO().DeltaTime);
  }

  float GetAnimTextL(float target = 2, float dur = 2,
                     int policy = iam_policy_crossfade) const noexcept {
    return iam_tween_float(ImGui::GetID(this), ImGui::GetID(2), target, dur,
                           iam_ease_preset(iam_ease_linear), policy,
                           ImGui::GetIO().DeltaTime);
  }

  float GetAnimTextR(float target = 2, float dur = 2,
                     int policy = iam_policy_crossfade) const noexcept {
    return iam_tween_float(ImGui::GetID(this), ImGui::GetID(3), target, dur,
                           iam_ease_preset(iam_ease_linear), policy,
                           ImGui::GetIO().DeltaTime);
  }

 public:
  InjectAnimation(ImFont* font, float size) noexcept
      : font_(font), size_(size) {}

  void Reset() noexcept {
    GetAlpha(true, 0, iam_policy_cut);
    GetAnimTextL(0, 0, iam_policy_cut);
    GetAnimTextR(0, 0, iam_policy_cut);
    finished_ = false;
  }

  void Render() noexcept {
    if (const auto alpha = GetAlpha(finished_); alpha == 0)
      return;
    else
      ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
    ImGui::PushFont(font_, size_);

    const auto f_dl         = ImGui::GetForegroundDrawList();
    const auto display_size = ImGui::GetIO().DisplaySize;

    const auto size_text_l = ImGui::CalcTextSize(text_l_);
    const auto size_text_r = ImGui::CalcTextSize(text_r_);
    const auto size_text_full =
        ImVec2(size_text_l.x + size_text_r.x, size_text_l.y);

    const auto pos_text_full = (display_size - size_text_full) / 2;

    f_dl->AddRectFilled(ImVec2(), display_size, ImGui::GetColorU32(0x88000000));

    int  text_vtx_begin = f_dl->VtxBuffer.Size;
    auto anim_text_l    = GetAnimTextL();
    if (anim_text_l > 0) {
      auto   anim = anim_text_l;
      ImVec2 pos;
      ImVec2 offset;
      float  alpha;
      if (anim <= 1) {
        anim   = 1 - std::pow(1 - anim, 3.0f);
        pos    = (display_size - size_text_l) / 2;
        offset = {0, (1 - anim) * size_text_l.y};
        alpha  = anim;
      } else {
        anim -= 1;
        anim                  = 1 - std::pow(1 - anim, 3.0f);
        const float x_stage_1 = (display_size.x - size_text_l.x) / 2;
        pos                   = pos_text_full;
        offset                = {(1 - anim) * (x_stage_1 - pos.x), 0};
        alpha                 = 1;
      }
      f_dl->AddText(pos + offset, ImGui::GetColorU32(0xFFFFFFFF, alpha),
                    text_l_);
    }
    if (anim_text_l >= 1.25) {
      auto anim_text_r = GetAnimTextR();
      if (anim_text_r < 1) {
        anim_text_r = 1 - std::pow(1 - anim_text_r, 3.0f);
      } else {
        if (anim_text_r >= 2) finished_ = true;
        anim_text_r = 1;
      }

      float  alpha = ImMin(1.0f, anim_text_r);
      ImVec2 pos{pos_text_full.x + size_text_l.x, pos_text_full.y};
      ImVec2 offset{0, (1 - alpha) * size_text_r.y / 2};

      f_dl->AddText(pos + offset, ImGui::GetColorU32(0xFFFFFFFF, alpha),
                    text_r_);
    }
    int text_vtx_end = f_dl->VtxBuffer.Size;

    VtxColorGradient(f_dl, text_vtx_begin, text_vtx_end,
                     ImDrawVert(pos_text_full - ImVec2(1, 1), {}, 0xFF8080FF),
                     ImDrawVert(pos_text_full, {}, 0xFF8080FF),
                     ImDrawVert(pos_text_full + size_text_full, {}, 0xFF3333CC),
                     ImDrawVert(pos_text_full + size_text_full + ImVec2(1, 1),
                                {}, 0xFF3333CC));

    ImGui::PopFont();
    ImGui::PopStyleVar();
  }

  bool IsFinished() const noexcept {
    return finished_ && GetAlpha(finished_) == 0;
  }
};
}  // namespace utils

#endif  // FUTALITY_RENDER_UTILS_INL
