//
// Created by addo6544 on 2026/10/21.
//

#ifndef FUTALITY_CLICK_GUI_H
#define FUTALITY_CLICK_GUI_H

#include <format>

#include "features/configure.h"
#include "imgui.h"
#include "rendering/font.h"
#include "utils/random.h"

namespace ft::menu {
struct ClickGuiTheme {
#pragma push_macro("COL")
#undef COL
#define COL(Name, Default)                          \
  ImU32 Name = Default;                             \
  ImU32 Get##Name(float alpha = 1) const noexcept { \
    return ImGui::GetColorU32(Name, alpha);         \
  }

  COL(BgPanelBase, 0xFF151515)
  COL(BgPanelElement, 0xFF1A1A1A)

  COL(BorderPanelElement, 0xFF262626)

  COL(BgCategoryButtonFocus, 0xFF242424)
  COL(ColorCategoryButtonIconFocus, 0xFF6666FF)
  COL(ColorCategoryButtonTextFocus, 0xFFFAFAFA)
  COL(ColorCategoryButtonIdle, 0xFF666666)

  COL(ColorPageButtonTextFocus, 0xFFFAFAFA)
  COL(ColorPageButtonTextIdle, 0xFF666666)
  COL(ColorPageButtonIndicator, 0xFF6666FF)

  COL(ColorGroupTitle, 0xFFFAFAFA)
  COL(BgGroup, 0xFF1A1A1A)
  COL(BorderGroup, 0xFF262626)

  COL(ColorOptionText, 0xFFFAFAFA)
  COL(ColorOverrideIndicator, 0xFF666666)
  COL(ColorOverrideIndicatorActive, 0xFF6666FF)

  COL(BgButton, 0xFF161616)
  COL(ColorButtonText, 0xFF727272)

  COL(ColorCheckBoxIndicator, 0xFFFAFAFA)
  COL(ColorCheckBoxBg, 0xFF141414)

  COL(ColorComboBoxBg, 0xFF141414)
  COL(ColorComboBoxText, 0xFF666666)

  COL(BgSlider, 0xFF141414)
  COL(ColorSliderValue, 0xFF6666FF)
  COL(ColorSliderTextTop, 0xFFFFFFFF)
  COL(ColorSliderTextBottom, 0xFF4D4D4D)

  COL(BorderPopup, 0xFF262626)
  COL(BgPopup, 0xFF1C1C1C)

  COL(BgComboBoxPopup, 0xFF161616)
  COL(ColorSelectableText, 0xFF666666)
  COL(ColorSelectableTextActive, 0xFF6666FF)

  COL(ColorConfigureButton, 0xFF666666)
  COL(ColorDeleteButton, 0xFF3D3DCC)

#pragma pop_macro("COL")
};

struct ClickGuiOptions {
  ClickGuiTheme* theme_;
  float          scale_;

  [[nodiscard]]
  ImVec2 Scale(const ImVec2& in) const noexcept {
    return in * scale_;
  }

  [[nodiscard]]
  ImVec2 Scale(const float x, const float y) const noexcept {
    return {x * scale_, y * scale_};
  }

  float Scale(const float x) const noexcept { return x * scale_; }
};

class FTClickGui {
  std::string               window_id_;
  configure::OptionManager* opt_mgr_;
  fonts::ClientFont*        icon_font_;
  fonts::CFontRenderer*     font_renderer_;
  i18n::Translator*         translator_;

  ImVec2 last_window_size_{};

  configure::OptionCategory* focused_category_ = nullptr;
  configure::OptionPage*     focused_page_     = nullptr;
  configure::OptionSubPage*  focused_sub_page  = nullptr;

  bool category_switched_ = true;
  bool page_switched_     = true;

  template <typename ValContainer, typename Type>
  struct ConfigurerAccessor {
    using Value = ft_prop::Property<Type>::ValueRef;

    static void Set(ValContainer* container, Value value) noexcept {
      if constexpr (std::derived_from<ValContainer, ft_prop::Property<Type>>) {
        container->SetBaseValue(value);
      } else {
        container->SetValue(value);
      }
    }

    static Value Get(ValContainer* container) noexcept {
      if constexpr (std::derived_from<ValContainer, ft_prop::Property<Type>>) {
        return container->GetBaseValue();
      } else {
        return container->GetValue();
      }
    }

    static ft_prop::Property<Type>* GetProp(ValContainer* container) noexcept {
      if constexpr (std::derived_from<ValContainer, ft_prop::Property<Type>>) {
        return container;
      } else {
        return container->GetParent()->GetParentProp();
      }
    }
  };

  template <typename PropType>
  struct EnumType {};
  template <>
  struct EnumType<ft_prop::ModeProperty> {
    using Type = ft_prop::Mode;
  };
  template <>
  struct EnumType<ft_prop::FlagProperty> {
    using Type = ft_prop::Flag;
  };

  template <typename Prop, typename PropValType>
  struct EnumAccessor {
    using ValType = EnumType<Prop>::Type;

    static const ValType* GetBegin(Prop* prop) noexcept {
      if constexpr (std::same_as<PropValType, ft_prop::Mode>)
        return prop->GetModesBegin();
      else
        return prop->GetFlagsBegin();
    }
    static int GetCount(Prop* prop) noexcept {
      if constexpr (std::same_as<PropValType, ft_prop::Mode>)
        return prop->GetModeCount();
      else
        return prop->GetFlagCount();
    }

    template <typename ValContainer>
    static void Set(ValContainer* container, ValType value) noexcept {
      using Accessor = ConfigurerAccessor<ValContainer, PropValType>;
      if constexpr (std::same_as<PropValType, ValType>) {
        Accessor::Set(container, value);
      } else {
        ft_prop::FlagSet set = Accessor::Get(container);
        if (set.contains(value))
          set.erase(value);
        else
          set.insert(value);
        Accessor::Set(container, set);
      }
    }
    template <typename ValContainer>
    static bool IsActivated(ValContainer* container, ValType value) noexcept {
      using Accessor = ConfigurerAccessor<ValContainer, PropValType>;
      if constexpr (std::same_as<PropValType, ValType>) {
        return Accessor::Get(container) == value;
      } else {
        ft_prop::FlagSet set = Accessor::Get(container);
        return set.contains(value);
      }
    }

    static std::string GetValueString(i18n::Translator* translator,
                                      Prop*             prop) noexcept {
      typename Prop::ValueRef value = prop->GetEffectiveValue();
      if constexpr (std::same_as<PropValType, ValType>) {
        return std::string(translator->Get(value->GetString()));
      } else {
        const ValType* m_begin = EnumAccessor::GetBegin(prop);
        const int      m_count = EnumAccessor::GetCount(prop);
        std::string    str;
        for (int m_idx = 0, a_idx = 0; m_idx < m_count; ++m_idx) {
          ft_prop::Flag flag = *(m_begin + m_idx);
          if (!IsActivated(prop, flag)) continue;
          if (a_idx > 0) str.append(", ");
          ++a_idx;
          str.append(translator->Get(flag->GetString()));
        }
        return str;
      }
    }
  };

  template <typename Container, typename PropType>
  void RenderComboBox(const ClickGuiOptions& opt, ImDrawList* dl,
                      Container* val_container) noexcept {
    using Type         = PropType::Value;
    using EnumAccessor = EnumAccessor<PropType, Type>;
    using Accessor     = ConfigurerAccessor<Container, Type>;

    using EnumType = EnumType<PropType>::Type;

    auto e_min = ImGui::GetItemRectMin();
    auto e_max = ImGui::GetItemRectMax();

    auto* prop = reinterpret_cast<PropType*>(Accessor::GetProp(val_container));

    if (ImGui::IsItemActivated()) {
      ImGui::OpenPopup(ImGui::GetID(1));
    }
    float alpha =
        iam_tween_float(ImGui::GetID(2), ImGui::GetID(1),
                        ImGui::IsPopupOpen(ImGui::GetID(1), 0) ? 1 : 0, 0.3f,
                        iam_ease_preset(iam_ease_out_cubic),
                        iam_policy_crossfade, ImGui::GetIO().DeltaTime);
    if (alpha > 0) {
      PushAlphaMul(alpha);
      ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
      bool popup = ImGui::BeginPopupEx(
          ImGui::GetID(1),
          ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar |
              ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground,
          false);
      auto p_data = ImGui::GetCurrentWindowRead();
      auto p_dl   = ImGui::GetWindowDrawList();
      p_dl->ChannelsSplit(2);
      p_dl->ChannelsSetCurrent(1);
      // modes
      const EnumType* m_begin = EnumAccessor::GetBegin(prop);
      const int       m_count = EnumAccessor::GetCount(prop);
      for (int m_idx = 0; m_idx < m_count; ++m_idx) {
        ImGui::PushID(m_idx);
        EnumType m_current = *(m_begin + m_idx);
        ImVec2   s_size    = opt.Scale(160, 18);
        if (ImGui::InvisibleButton("", s_size)) {
          EnumAccessor::Set(val_container, m_current);
        }
        ImU32 text_color = EnumAccessor::IsActivated(val_container, m_current)
                               ? opt.theme_->GetColorSelectableTextActive()
                               : opt.theme_->GetColorSelectableText();
        text_color       = ImGui::ColorConvertFloat4ToU32(iam_tween_color(
            ImGui::GetID(1), ImGui::GetID(0),
            ImGui::ColorConvertU32ToFloat4(text_color), 0.3f,
            iam_ease_preset(iam_ease_out_cubic), iam_policy_crossfade,
            iam_col_srgb, ImGui::GetIO().DeltaTime));
        std::string text =
            std::string(translator_->Get(m_current->GetString()));
        utils::ToSingleLine(text);
        ImVec2 text_size = ImGui::CalcTextSize(text.c_str());
        ImVec2 s_pos     = ImGui::GetItemRectMin();
        p_dl->AddText(s_pos + opt.Scale(6, (s_size.y - text_size.y) / 2.0f),
                      text_color, text.c_str());
        ImGui::PopID();
      }
      popup ? ImGui::EndPopup() : ImGui::End();
      p_dl->ChannelsSetCurrent(0);
      // popup bg
      {
        auto p_min = p_data->Pos;
        auto p_max = p_min + p_data->Size;
        p_dl->AddRectFilled(p_min, p_max, opt.theme_->GetBgComboBoxPopup(),
                            opt.Scale(4));
      }
      p_dl->ChannelsMerge();
      ImGui::PopStyleVar(2);
    }

    dl->AddRectFilled(e_min, e_max, opt.theme_->GetColorCheckBoxBg(),
                      opt.Scale(3));

    std::string value_text = EnumAccessor::GetValueString(translator_, prop);
    utils::ToSingleLine(value_text);
    ImVec2 value_text_size = ImGui::CalcTextSize(value_text.c_str());
    dl->AddText(e_min + ImVec2(opt.Scale(6),
                               (e_max.y - e_min.y - value_text_size.y) / 2.0f),
                opt.theme_->GetColorComboBoxText(), value_text.c_str());
  }

  template <typename Container>
  void RenderBoolConfigurer(const ClickGuiOptions& opt, ImDrawList* dl,
                            Container* val_container) noexcept {
    using Accessor =
        ConfigurerAccessor<Container, ft_prop::BoolProperty::ValueRef>;
    if (ImGui::IsItemClicked(0)) {
      Accessor::Set(val_container, !Accessor::Get(val_container));
    }

    auto e_min = ImGui::GetItemRectMin();
    auto e_max = ImGui::GetItemRectMax();

    dl->AddRectFilled(e_min, e_max, opt.theme_->GetColorCheckBoxBg(),
                      opt.Scale(3));
    float indicator_alpha =
        iam_tween_float(ImGui::GetItemID(), ImGui::GetID(val_container),
                        Accessor::Get(val_container) ? 1 : 0, 0.3f,
                        iam_ease_preset(iam_ease_out_cubic),
                        iam_policy_crossfade, ImGui::GetIO().DeltaTime);
    if (indicator_alpha <= 0) return;

    dl->PathLineTo(e_min + opt.Scale(3, 7));
    dl->PathLineTo(e_min + opt.Scale(6, 10));
    dl->PathLineTo(e_min + opt.Scale(12, 4));
    dl->PathStroke(opt.theme_->GetColorCheckBoxIndicator(indicator_alpha),
                   opt.Scale(2));
  }
  template <typename Container, typename Type>
  void RenderNumberConfigurer(const ClickGuiOptions& opt, ImDrawList* dl,
                              Container* val_container) noexcept {
    using Accessor =
        ConfigurerAccessor<Container,
                           typename ft_prop::Property<Type>::ValueRef>;

    auto e_min  = ImGui::GetItemRectMin();
    auto e_max  = ImGui::GetItemRectMax();
    auto e_size = ImGui::GetItemRectSize();

    auto prop = reinterpret_cast<ft_prop::INumberProperty<Type>*>(
        Accessor::GetProp(val_container));

    auto min_value  = prop->GetMinValue();
    auto max_value  = prop->GetMaxValue();
    auto step_value = prop->GetStepValue();

    auto value_range = max_value - min_value;

    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0)) {
      const double relativeX    = ImGui::GetMousePos().x - e_min.x;
      const double mousePercent = relativeX / e_size.x;

      Accessor::Set(
          val_container,
          std::clamp(static_cast<Type>(min_value + mousePercent * value_range),
                     min_value, max_value));
    }

    dl->PushClipRect(e_min, e_max, true);

    dl->AddRectFilled(e_min, e_max, opt.theme_->GetBgSlider(), opt.Scale(3));

    auto value         = Accessor::Get(val_container);
    auto value_percent = static_cast<float>(
        static_cast<double>(value - min_value) / value_range);
    std::string value_str = std::vformat("{}", std::make_format_args(value));
    ImVec2      text_size = font_renderer_->GetFormattedTextSize(value_str);
    ImVec2      text_pos =
        ImVec2(e_min.x + (e_size.x - opt.Scale(2) - text_size.x) / 2,
               e_min.y + (e_size.y - opt.Scale(2) - text_size.y) / 2);

    font_renderer_->DrawText(dl, text_pos,
                             opt.theme_->GetColorSliderTextBottom(), value_str,
                             opt.Scale(12));

    auto valueRectMin = e_min + opt.Scale(1, 1);
    auto valueRectMax =
        ImVec2(e_min.x + opt.scale_ + (e_size.x - opt.Scale(2)) * value_percent,
               e_max.y - opt.scale_);
    if (valueRectMax.x > valueRectMin.x) {
      ImU32 highlightedTextColor = opt.theme_->GetColorSliderTextTop();
      dl->PushClipRect(valueRectMin, valueRectMax, true);
      dl->AddRectFilled(
          valueRectMin,
          ImVec2(ImMax(valueRectMin.x + opt.Scale(4), valueRectMax.x),
                 valueRectMax.y),
          opt.theme_->GetColorSliderValue(), opt.Scale(2));
      font_renderer_->DrawText(dl, text_pos, highlightedTextColor, value_str,
                               opt.Scale(12), true);
      dl->PopClipRect();
    }

    dl->PopClipRect();
  }
  template <typename Container>
  void RenderModeConfigurer(const ClickGuiOptions& opt, ImDrawList* dl,
                            Container* val_container) noexcept {
    RenderComboBox<Container, ft_prop::ModeProperty>(opt, dl, val_container);
  }
  template <typename Container>
  void RenderFlagConfigurer(const ClickGuiOptions& opt, ImDrawList* dl,
                            Container* val_container) noexcept {
    RenderComboBox<Container, ft_prop::FlagProperty>(opt, dl, val_container);
  }

  void RenderOption(const ClickGuiOptions& opt, ImDrawList* o_dl,
                    configure::Option* option, const ImVec2& o_pos,
                    const ImVec2& o_size) noexcept;

  void SwitchFocusedSubPage(configure::OptionSubPage* sub_page) noexcept {
    focused_sub_page = sub_page;
  }
  void SwitchFocusedPage(configure::OptionPage* page) noexcept {
    page_switched_ = true;
    focused_page_  = page;
    SwitchFocusedSubPage(page->GetSubPagesView().front());
  }
  void SwitchFocusedCategory(configure::OptionCategory* category) noexcept {
    category_switched_ = true;
    focused_category_  = category;
    SwitchFocusedPage(category->GetPagesView().front());
  }

  void ResetFrameFlags() noexcept {
    category_switched_ = false;
    page_switched_     = false;
  }

  static float GetGlobalAlpha() noexcept { return ImGui::GetStyle().Alpha; }
  static void  PushAlphaMul(float mul) noexcept {
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, GetGlobalAlpha() * mul);
  }

 public:
  explicit FTClickGui(configure::OptionManager* opt_mgr,
                      fonts::ClientFont*        icon_font,
                      fonts::CFontRenderer*     font_renderer,
                      i18n::Translator*         translator)
      : window_id_(utils::RandomString(16)),
        opt_mgr_(opt_mgr),
        icon_font_(icon_font),
        font_renderer_(font_renderer),
        translator_(translator) {
    SwitchFocusedCategory(opt_mgr->GetOptions().front());
  }

  void Render(const ClickGuiOptions& opt) noexcept;
};
}  // namespace ft::menu

#endif  // FUTALITY_CLICK_GUI_H
