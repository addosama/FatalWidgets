//
// Created by addo6544 on 2026/10/21.
//

#include "click_gui.h"

namespace ft::menu {
void FTClickGui::Render(const ClickGuiOptions& opt) noexcept {
  const auto& display_size = ImGui::GetIO().DisplaySize;
  const auto  w_size       = opt.Scale(848, 588);
  // Re-center when the menu size changes, so the scaled window does not stay
  // anchored to its old top-left corner.
  if (w_size.x != last_window_size_.x || w_size.y != last_window_size_.y) {
    last_window_size_ = w_size;
    ImGui::SetNextWindowPos((display_size - w_size) / 2);
  }
  ImGui::SetNextWindowSize(w_size);

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));

  ImGui::Begin(window_id_.c_str(), nullptr,
               ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoCollapse |
                   ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);

  ImVec2      w_pos = ImGui::GetWindowPos();
  ImDrawList* w_dl  = ImGui::GetWindowDrawList();
  w_dl->AddRectFilled(w_pos, w_pos + w_size, opt.theme_->GetBgPanelBase(),
                      opt.Scale(6));

  const ImVec2 titlebar_size  = {w_size.x, opt.Scale(51)};
  const ImVec2 bottombar_size = {w_size.x, opt.Scale(29)};

  // Title Bar
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(opt.Scale(20), 0));
  ImGui::BeginChild(
      ImGui::GetID(0), titlebar_size, ImGuiChildFlags_AlwaysUseWindowPadding,
      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
  {
    auto titlebar_dl = ImGui::GetWindowDrawList();

    // bg & border
    titlebar_dl->AddRectFilled(w_pos, w_pos + titlebar_size,
                               opt.theme_->GetBgPanelElement(), opt.Scale(6),
                               ImDrawFlags_RoundCornersTop);
    titlebar_dl->AddRectFilled(w_pos + ImVec2(0, titlebar_size.y - opt.scale_),
                               w_pos + titlebar_size,
                               opt.theme_->GetBorderPanelElement());

    // title text
    font_renderer_->GetBoldFont()->Push(opt.Scale(20));
    static std::string_view title_text = "FUTALITY";
    ImVec2 title_text_size             = ImGui::CalcTextSize(title_text.data());
    ImGui::SetCursorPosY((titlebar_size.y - title_text_size.y) / 2.0f);
    ImGui::Dummy(title_text_size);
    utils::DrawFatalityTitle(
        ImGui::GetItemID(), titlebar_dl, ImGui::GetItemRectMin(), title_text,
        opt.Scale(1), ImGui::GetColorU32(0xFFFFFFFF),
        ImGui::GetColorU32(0xFF5A05EB), ImGui::GetColorU32(0xFFF03246));
    ImGui::PopFont();

    ImGui::SameLine(0, opt.Scale(20));

    // categories
    {
      ImGui::PushID(0);
      titlebar_dl->ChannelsSplit(2);
      titlebar_dl->ChannelsSetCurrent(1);

      float  focus_bg_y = (titlebar_size.y - opt.Scale(28)) / 2.0f;
      ImVec2 focus_bg_mn_mx;

      for (auto category : opt_mgr_->GetOptions()) {
        ImGui::SetCursorPosY(focus_bg_y);
        ImGui::PushID(category);
        ImVec2 button_size   = opt.Scale(16, 28);
        auto   category_icon = category->GetIcon();
        auto category_text = std::string(translator_->Get(category->i18n_key_));
        utils::ToUpper(utils::ToSingleLine(category_text));
        font_renderer_->GetRegularFont()->Push(opt.Scale(12));
        auto text_size = ImGui::CalcTextSize(category_text.c_str());
        button_size.x += text_size.x;
        icon_font_->Push(opt.Scale(16));
        auto icon_size = ImGui::CalcTextSize(
            reinterpret_cast<const char*>(category_icon.data()));
        button_size.x += icon_size.x;

        if (ImGui::InvisibleButton("", button_size)) {
          SwitchFocusedCategory(category);
        }
        bool   focus      = focused_category_ == category;
        ImVec2 button_pos = ImGui::GetItemRectMin();

        ImU32 icon_color = focus ? opt.theme_->GetColorCategoryButtonIconFocus()
                                 : opt.theme_->GetColorCategoryButtonIdle();
        ImU32 text_color = focus ? opt.theme_->GetColorCategoryButtonTextFocus()
                                 : opt.theme_->GetColorCategoryButtonIdle();

        icon_color = ImGui::ColorConvertFloat4ToU32(iam_tween_color(
            ImGui::GetID(0), ImGui::GetID(0),
            ImGui::ColorConvertU32ToFloat4(icon_color), 0.3f,
            iam_ease_preset(iam_ease_out_cubic), iam_policy_crossfade,
            iam_col_srgb, ImGui::GetIO().DeltaTime));
        text_color = ImGui::ColorConvertFloat4ToU32(iam_tween_color(
            ImGui::GetID(0), ImGui::GetID(1),
            ImGui::ColorConvertU32ToFloat4(text_color), 0.3f,
            iam_ease_preset(iam_ease_out_cubic), iam_policy_crossfade,
            iam_col_srgb, ImGui::GetIO().DeltaTime));

        // Render Icon
        titlebar_dl->AddText(
            button_pos +
                ImVec2(opt.Scale(6), (button_size.y - icon_size.y) / 2),
            icon_color, reinterpret_cast<const char*>(category_icon.cbegin()),
            reinterpret_cast<const char*>(category_icon.cend()));
        ImGui::PopFont();

        // Render Text
        titlebar_dl->AddText(
            button_pos + ImVec2(opt.Scale(10) + icon_size.x,
                                (button_size.y - text_size.y) / 2),
            text_color, category_text.c_str());
        ImGui::PopFont();
        ImGui::PopID();

        ImGui::SameLine(0, opt.Scale(2));

        if (focus) {
          focus_bg_mn_mx = ImVec2(button_pos.x - w_pos.x,
                                  button_pos.x - w_pos.x + button_size.x);
        }
      }

      // focused category button bg
      titlebar_dl->ChannelsSetCurrent(0);
      focus_bg_mn_mx =
          iam_tween_vec2(ImGui::GetID(0), ImGui::GetID(0), focus_bg_mn_mx, 0.3f,
                         iam_ease_preset(iam_ease_out_cubic),
                         iam_policy_crossfade, ImGui::GetIO().DeltaTime);
      focus_bg_mn_mx.x += w_pos.x;
      focus_bg_mn_mx.y += w_pos.x;
      focus_bg_y += w_pos.y;
      titlebar_dl->AddRectFilled(
          ImVec2(focus_bg_mn_mx.x, focus_bg_y),
          ImVec2(focus_bg_mn_mx.y, focus_bg_y + opt.Scale(28)),
          opt.theme_->GetBgCategoryButtonFocus(), opt.Scale(4));
      titlebar_dl->ChannelsMerge();
      ImGui::PopID();
    }
  }
  ImGui::EndChild();
  ImGui::PopStyleVar();

  // Content
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, opt.Scale(12, 14));
  ImGui::BeginChild(
      ImGui::GetID(1),
      ImVec2(w_size.x, w_size.y - titlebar_size.y - bottombar_size.y),
      ImGuiChildFlags_AlwaysUseWindowPadding,
      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
  {
    // page select
    if (focused_category_->GetPagesView().size() > 1) {
      auto ps_size = ImVec2(ImGui::GetContentRegionAvail().x, opt.Scale(24));
      ImGui::BeginChild(
          ImGui::GetID(0), ps_size, 0,
          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
      auto ps_pos = ImGui::GetWindowPos();
      auto ps_dl  = ImGui::GetWindowDrawList();

      // [min_x, max_x]
      ImVec2 focus_indicator_area;
      float  focus_indicator_y = ps_size.y - opt.Scale(4);

      for (auto page : focused_category_->GetPagesView()) {
        ImGui::PushID(page);
        font_renderer_->GetRegularFont()->Push(opt.Scale(12));
        std::string page_text = std::string(translator_->Get(page->i18n_key_));
        utils::ToSingleLine(page_text);
        ImVec2 text_size = ImGui::CalcTextSize(page_text.c_str());
        ImVec2 text_pos  = ImVec2(
            opt.Scale(4), opt.Scale(2) + (opt.Scale(18) - text_size.y) / 2);
        ImVec2 button_size = ImVec2(text_size.x + opt.Scale(8), opt.Scale(24));

        if (ImGui::InvisibleButton("", button_size)) {
          SwitchFocusedPage(page);
        }
        ImVec2 button_pos = ImGui::GetItemRectMin();
        bool   focus      = focused_page_ == page;
        ImU32  text_color = focus ? opt.theme_->GetColorPageButtonTextFocus()
                                  : opt.theme_->GetColorPageButtonTextIdle();
        text_color        = ImGui::ColorConvertFloat4ToU32(iam_tween_color(
            ImGui::GetID(0), ImGui::GetID(0),
            ImGui::ColorConvertU32ToFloat4(text_color), 0.3f,
            iam_ease_preset(iam_ease_out_cubic),
            category_switched_ ? iam_policy_cut : iam_policy_crossfade,
            iam_col_srgb, ImGui::GetIO().DeltaTime));

        ps_dl->AddText(button_pos + text_pos, text_color, page_text.c_str());

        if (focus) {
          focus_indicator_area = {
              button_pos.x - ps_pos.x + opt.Scale(2),
              button_pos.x - ps_pos.x + button_size.x - opt.Scale(2)};
        }

        ImGui::PopFont();
        ImGui::PopID();

        ImGui::SameLine(0, opt.Scale(4));
      }

      focus_indicator_area = iam_tween_vec2(
          ImGui::GetID(0), ImGui::GetID(0), focus_indicator_area, 0.3f,
          iam_ease_preset(iam_ease_out_cubic),
          category_switched_ ? iam_policy_cut : iam_policy_crossfade,
          ImGui::GetIO().DeltaTime);
      utils::HQRoundedRectFilled(
          ps_dl, ps_pos + ImVec2(focus_indicator_area.x, focus_indicator_y),
          ps_pos +
              ImVec2(focus_indicator_area.y, focus_indicator_y + opt.Scale(2)),
          opt.theme_->GetColorPageButtonIndicator(), opt.scale_);

      ImGui::EndChild();

      ImGui::Dummy(opt.Scale(0, 6));
    }

    // subpage select
    if (focused_page_->GetSubPagesView().size() > 1) {
      auto sps_size = ImVec2(opt.Scale(110), ImGui::GetContentRegionAvail().y);
      ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, opt.Scale(2, 8));
      ImGui::BeginChild(
          ImGui::GetID(1), sps_size, ImGuiChildFlags_AlwaysUseWindowPadding,
          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
      auto sps_pos = ImGui::GetWindowPos();
      auto sps_dl  = ImGui::GetWindowDrawList();

      float focus_indicator_x = ImGui::GetCursorPos().x;
      float focus_indicator_y;

      for (auto sub_page : focused_page_->GetSubPagesView()) {
        ImGui::PushID(sub_page);
        font_renderer_->GetRegularFont()->Push(opt.Scale(12));

        std::string sub_page_text =
            std::string(translator_->Get(sub_page->i18n_key_));
        utils::ToSingleLine(sub_page_text);

        ImVec2 text_size   = ImGui::CalcTextSize(sub_page_text.c_str());
        ImVec2 button_size = ImVec2(opt.Scale(14) + text_size.x, opt.Scale(18));

        if (ImGui::InvisibleButton("", button_size)) {
          SwitchFocusedSubPage(sub_page);
        }
        ImVec2 button_pos = ImGui::GetItemRectMin();
        bool   focus      = focused_sub_page == sub_page;
        ImU32  text_color = focus ? opt.theme_->GetColorPageButtonTextFocus()
                                  : opt.theme_->GetColorPageButtonTextIdle();
        text_color        = ImGui::ColorConvertFloat4ToU32(iam_tween_color(
            ImGui::GetID(0), ImGui::GetID(0),
            ImGui::ColorConvertU32ToFloat4(text_color), 0.3f,
            iam_ease_preset(iam_ease_out_cubic),
            page_switched_ ? iam_policy_cut : iam_policy_crossfade,
            iam_col_srgb, ImGui::GetIO().DeltaTime));

        sps_dl->AddText(button_pos + ImVec2(opt.Scale(8),
                                            (button_size.y - text_size.y) / 2),
                        text_color, sub_page_text.c_str());

        if (focus) {
          focus_indicator_y = button_pos.y - sps_pos.y;
        }

        ImGui::PopFont();
        ImGui::PopID();

        ImGui::Dummy(opt.Scale(0, 4));
      }

      focus_indicator_y = iam_tween_float(
          ImGui::GetID(0), ImGui::GetID(0), focus_indicator_y, 0.3f,
          iam_ease_preset(iam_ease_out_cubic),
          page_switched_ ? iam_policy_cut : iam_policy_crossfade,
          ImGui::GetIO().DeltaTime);
      utils::HQRoundedRectFilled(
          sps_dl, sps_pos + ImVec2(focus_indicator_x, focus_indicator_y),
          sps_pos + ImVec2(focus_indicator_x, focus_indicator_y) +
              opt.Scale(2, 18),
          opt.theme_->GetColorPageButtonIndicator(), opt.scale_);

      ImGui::EndChild();
      ImGui::PopStyleVar();

      ImGui::SameLine(0, opt.scale_);
    }

    // groups
    ImVec2 groups_size = ImGui::GetContentRegionAvail();
    ImGui::BeginChild(ImGui::GetID(focused_sub_page), groups_size);

    auto CalcGroupHeight = [opt](configure::OptionGroup* group,
                                 size_t group_idx, size_t group_count,
                                 float full_height) -> float {
      switch (group->GetHeightPolicy()) {
        case configure::OptionGroup::HeightPolicy::kAuto:
          if (group_count <= 3) {
            return full_height;
          }
        case configure::OptionGroup::HeightPolicy::kSuit: {
          const auto option_count = group->GetOptionsView().size();
          return opt.Scale(34) + option_count * opt.Scale(28);
        }
        case configure::OptionGroup::HeightPolicy::kFull:
          return full_height;
        case configure::OptionGroup::HeightPolicy::kFixed:
          return group->GetFixedHeight();
      }
      return full_height;
    };

    auto RenderGroup = [this, opt](ImVec2 size, configure::OptionGroup* group) {
      ImGui::BeginGroup();

      ImGui::Dummy(opt.Scale(0, 6));
      ImVec2 base_pos = ImGui::GetItemRectMin();
      size.y -= opt.Scale(6);

      ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, opt.Scale(18, 16));
      font_renderer_->GetRegularFont()->Push(opt.Scale(12));
      ImGui::BeginChild(ImGui::GetID(group), size,
                        ImGuiChildFlags_AlwaysUseWindowPadding);
      auto   g_dl  = ImGui::GetWindowDrawList();
      auto   g_pos = ImGui::GetWindowPos();
      ImVec2 g_max = g_pos + size;
      // text & background
      {
        std::string text = std::string(translator_->Get(group->i18n_key_));
        utils::ToSingleLine(text);
        g_dl->ChannelsSplit(2);
        // text
        g_dl->ChannelsSetCurrent(1);
        ImVec2 text_pos  = base_pos + opt.Scale(15, 0);
        ImVec2 text_size = ImGui::CalcTextSize(text.c_str());
        g_dl->PushClipRect(base_pos, g_max);
        g_dl->AddText(text_pos, opt.theme_->GetColorGroupTitle(), text.c_str());
        g_dl->PopClipRect();

        // bg & border
        g_dl->ChannelsSetCurrent(0);
        const float radius = opt.Scale(4);
        g_dl->AddRectFilled(g_pos, g_max, opt.theme_->GetBgGroup(), radius);
        // border
        {
          float offset =
              g_dl->Flags & ImDrawListFlags_AntiAliasedLines ? 0.5f : 0;

          const auto rc_rt =
              ImVec2(g_max.x - radius - offset, g_pos.y + radius + offset);
          const auto rc_rb = g_max - ImVec2(radius + offset, radius + offset);
          const auto rc_lb =
              ImVec2(g_pos.x + radius + offset, g_max.y - radius - offset);
          const auto rc_lt = g_pos + ImVec2(radius + offset, radius + offset);

          // top r-part to right
          g_dl->PathLineTo(g_pos + ImVec2(opt.Scale(20) + text_size.x, offset));
          g_dl->PathLineTo(ImVec2(rc_rt.x - opt.scale_, g_pos.y + offset));
          g_dl->PathArcToFast(rc_rt, radius, 9, 12);

          // right to bottom
          g_dl->PathLineTo(ImVec2(g_max.x - offset, rc_rb.y - opt.scale_));
          g_dl->PathArcToFast(rc_rb, radius, 0, 3);

          // bottom to left
          g_dl->PathLineTo(ImVec2(rc_lb.x + opt.scale_, g_max.y - offset));
          g_dl->PathArcToFast(rc_lb, radius, 3, 6);

          // left to top
          g_dl->PathLineTo(ImVec2(g_pos.x + offset, rc_lt.y + opt.scale_));
          g_dl->PathArcToFast(rc_lt, radius, 6, 9);

          // top l-part
          g_dl->PathLineTo(g_pos + ImVec2(opt.Scale(10), offset));

          g_dl->PathStroke(opt.theme_->GetBorderGroup(), opt.scale_);
        }
        g_dl->ChannelsMerge();
      }
      // options
      {
        const auto&  options = group->GetOptionsView();
        const ImVec2 o_size{ImGui::GetContentRegionAvail().x, opt.Scale(24)};
        for (size_t i = 0; i < options.size(); ++i) {
          auto option = options[i];
          if (i > 0) ImGui::Dummy(opt.Scale(0, 4));

          ImGui::BeginChild(ImGui::GetID(option), o_size);
          RenderOption(opt, ImGui::GetWindowDrawList(), option,
                       ImGui::GetWindowPos(), o_size);
          ImGui::EndChild();
        }
      }
      ImGui::EndChild();
      ImGui::PopFont();
      ImGui::PopStyleVar();
      ImGui::EndGroup();
    };

    float       single_group_width = (groups_size.x - opt.Scale(28)) / 3.0f;
    const auto& groups             = focused_sub_page->GetGroupsView();
    struct GroupRenderInfo {
      size_t idx;
      ImVec2 size;
    };
    struct LineInfo {
      std::vector<GroupRenderInfo> groups;
      float                        height = 0;
    };
    std::array<LineInfo, 3> lines;

    for (size_t group_idx = 0; group_idx < groups.size(); ++group_idx) {
      auto   group = groups[group_idx];
      ImVec2 size  = {
          single_group_width,
          CalcGroupHeight(group, group_idx, groups.size(), groups_size.y)};

      int   best_line  = 0;
      float min_height = FLT_MAX;
      for (int i = 0; i < 3; ++i) {
        const auto& line = lines[i];
        if (line.height < min_height && line.height + size.y <= groups_size.y) {
          best_line  = i;
          min_height = line.height;
        }
      }

      auto& line = lines[best_line];
      line.groups.emplace_back(group_idx, size);
      line.height += size.y + opt.Scale(7);
    }

    for (int i = 0; i < 3; ++i) {
      if (i > 0) ImGui::SameLine(0, opt.Scale(14));
      ImGui::BeginGroup();
      for (size_t j = 0; j < lines[i].groups.size(); ++j) {
        if (j > 0) ImGui::Dummy(opt.Scale(0, 7));
        const auto& [idx, size] = lines[i].groups[j];
        RenderGroup(size, groups[idx]);
      }
      ImGui::EndGroup();
    }

    ImGui::EndChild();
  }
  ImGui::EndChild();
  ImGui::PopStyleVar();

  // Bottom Bar
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(opt.Scale(20), 0));
  ImGui::BeginChild(
      ImGui::GetID(2), bottombar_size, ImGuiChildFlags_AlwaysUseWindowPadding,
      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
  {
    auto bottombar_pos = ImGui::GetWindowPos();
    auto bottombar_dl  = ImGui::GetWindowDrawList();

    // bg & border
    bottombar_dl->AddRectFilled(bottombar_pos, bottombar_pos + bottombar_size,
                                opt.theme_->GetBgPanelElement(), opt.Scale(6),
                                ImDrawFlags_RoundCornersBottom);
    bottombar_dl->AddRectFilled(
        bottombar_pos, bottombar_pos + ImVec2(bottombar_size.x, opt.scale_),
        opt.theme_->GetBorderPanelElement());
  }
  ImGui::EndChild();
  ImGui::PopStyleVar();

  // Bar Shadow
  {
    auto shadow_col = ImGui::GetColorU32(static_cast<ImU32>(0x44000000));
    // bottom
    {
      auto   bottombar_pos = ImGui::GetItemRectMin();
      ImVec2 shadow_min =
          ImVec2(bottombar_pos.x, bottombar_pos.y - opt.Scale(10));
      ImVec2 shadow_max = bottombar_pos + ImVec2(bottombar_size.x, 0);
      w_dl->AddRectFilledMultiColor(shadow_min, shadow_max, 0, 0, shadow_col,
                                    shadow_col);
    }
    // title
    {
      ImVec2 shadow_min = ImVec2(w_pos.x, w_pos.y + titlebar_size.y);
      ImVec2 shadow_max = shadow_min + ImVec2(titlebar_size.x, opt.Scale(10));
      w_dl->AddRectFilledMultiColor(shadow_min, shadow_max, shadow_col,
                                    shadow_col, 0, 0);
    }
  }

  ImGui::End();

  ImGui::PopStyleVar(2);

  ResetFrameFlags();
}

void FTClickGui::RenderOption(const ClickGuiOptions& opt, ImDrawList* o_dl,
                              configure::Option* option, const ImVec2& o_pos,
                              const ImVec2& o_size) noexcept {
  {
    auto option_text = std::string(translator_->Get(option->i18n_key_));
    utils::ToSingleLine(option_text);
    float font_size = opt.Scale(12);
    auto  o_text_size =
        font_renderer_->GetFormattedTextSize(option_text, font_size);
    auto text_pos =
        o_pos + ImVec2(opt.Scale(2), (o_size.y - o_text_size.y) / 2.0f);
    ImGui::PushID(-1);
    if (option->GetProperty()->IsOverridingEnabled()) {
      auto override = option->GetProperty()->GetIOverrideData();
      if (override->GetEntryCount() > 0) {
        ImU32 color = override->HasActivatedEntry()
                          ? opt.theme_->GetColorOverrideIndicatorActive()
                          : opt.theme_->GetColorOverrideIndicator();
        o_dl->AddCircleFilled(
            o_pos + ImVec2(opt.Scale(2), std::ceil(o_size.y / 2.0f)),
            opt.Scale(2), color);
        text_pos.x += opt.Scale(8);
      }
    }
    ImGui::PopID();
    font_renderer_->DrawFormattedText(o_dl, text_pos,
                                      opt.theme_->GetColorOptionText(),
                                      option_text, font_size);
  }
  float element_x = o_size.x;
  do {
    ImVec2 configurer_size = ImVec2();
    using namespace configure::option_flags;
    unsigned o_flags = option->GetFlags() & kMaskFlag;
    unsigned o_type  = option->GetFlags() & kMaskType;
    if (o_flags & kFlagNumberType) {
      configurer_size = opt.Scale(80, 16);
    } else if (o_type == kTypeBool) {
      configurer_size = opt.Scale(14, 14);
    } else if (o_type == kTypeMode || o_type == kTypeFlag) {
      configurer_size = opt.Scale(80, 22);
    } else
      break;

    ImGui::PushID(0);
    element_x -= configurer_size.x;
    ImGui::SetCursorPos(
        ImVec2(element_x, (o_size.y - configurer_size.y) / 2.0f));
    ImGui::PushID(1);
    ImGui::InvisibleButton("", configurer_size);
    switch (o_type) {
      using namespace ft_prop;

      case kTypeInt:
        RenderNumberConfigurer<IntProperty, IntProperty::ValueRef>(
            opt, o_dl, reinterpret_cast<IntProperty*>(option->GetProperty()));
        break;
      case kTypeFloat:
        RenderNumberConfigurer<FloatProperty, FloatProperty::ValueRef>(
            opt, o_dl, reinterpret_cast<FloatProperty*>(option->GetProperty()));
        break;
      case kTypeBool:
        RenderBoolConfigurer(
            opt, o_dl, reinterpret_cast<BoolProperty*>(option->GetProperty()));
        break;
      case kTypeMode:
        RenderModeConfigurer(
            opt, o_dl, reinterpret_cast<ModeProperty*>(option->GetProperty()));
        break;
      case kTypeFlag:
        RenderFlagConfigurer(
            opt, o_dl, reinterpret_cast<FlagProperty*>(option->GetProperty()));
        break;

      default:
        break;
    }
    ImGui::PopID();
    if (option->GetProperty()->IsOverridingEnabled()) {
      ImGui::PushID(2);
      if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
        ImGui::OpenPopup(ImGui::GetID(1));
      }

      float alpha =
          iam_tween_float(ImGui::GetID(2), ImGui::GetID(1),
                          ImGui::IsPopupOpen(ImGui::GetID(1), 0) ? 1 : 0, 0.3f,
                          iam_ease_preset(iam_ease_out_cubic),
                          iam_policy_crossfade, ImGui::GetIO().DeltaTime);

      if (alpha > 0) {
        PushAlphaMul(alpha);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, opt.Scale(10, 10));
        bool popup  = ImGui::BeginPopupEx(ImGui::GetID(1),
                                          ImGuiWindowFlags_AlwaysAutoResize |
                                              ImGuiWindowFlags_NoTitleBar |
                                              ImGuiWindowFlags_NoSavedSettings |
                                              ImGuiWindowFlags_NoBackground,
                                          false);
        auto p_data = ImGui::GetCurrentWindowRead();
        auto p_dl   = ImGui::GetWindowDrawList();
        p_dl->ChannelsSplit(2);
        p_dl->ChannelsSetCurrent(1);
        // keybind & override
        {
          auto prop          = option->GetProperty();
          auto override_data = prop->GetIOverrideData();
          auto add_pos       = ImGui::GetCursorScreenPos();
          auto add_size      = opt.Scale(165, 24);
          auto add_text =
              std::string(translator_->Get("menu.option.override.Add"));
          auto text_size = ImGui::CalcTextSize(add_text.c_str());
          utils::ToSingleLine(add_text);
          ImGui::PushID(0);
          if (ImGui::InvisibleButton("", add_size)) {
            override_data->CreateDefaultEntry();
          }
          p_dl->AddRectFilled(add_pos, add_pos + add_size,
                              opt.theme_->GetBgButton(), opt.Scale(4));
          p_dl->AddText(add_pos + (add_size - text_size) / 2.0f,
                        opt.theme_->GetColorButtonText(), add_text.c_str());
          ImGui::PopID();

          for (size_t i = 0; i < override_data->GetEntryCount(); ++i) {
            ImGui::Dummy(opt.Scale(0, 8));
            auto entry      = override_data->GetEntryAt(i);
            auto entry_size = opt.Scale(165, 32);
            ImGui::BeginChild(ImGui::GetID(entry), entry_size, 0,
                              ImGuiWindowFlags_NoScrollbar |
                                  ImGuiWindowFlags_NoScrollWithMouse);
            auto e_dl = ImGui::GetWindowDrawList();

            // keybind button
            ImGui::PushID(0);
            if (ImGui::InvisibleButton("", opt.Scale(32, 32))) {
              // todo listen keybind
            }
            {
              ImVec2 b_pos  = ImGui::GetItemRectMin();
              ImVec2 b_size = ImGui::GetItemRectSize();
              e_dl->AddRectFilled(b_pos, b_pos + b_size,
                                  opt.theme_->GetBgButton(), opt.Scale(4));
              auto current_key = static_cast<ImGuiKey>(entry->GetKeybind());
              if (current_key != 0 && ImGui::IsNamedKeyOrMod(current_key)) {
                const char* b_text = ImGui::GetKeyName(current_key);
                e_dl->AddText(b_pos + (b_size - text_size) / 2.0f,
                              opt.theme_->GetColorButtonText(), b_text);
                // todo draw icon for mouse button instead drawing text
              }
            }
            ImGui::PopID();

            ImGui::SameLine(0, opt.Scale(8));

            // active mode button
            ImGui::PushID(1);
            {
              ImVec2 button_size = opt.Scale(75, 20);
              ImGui::SetCursorPosY((entry_size.y - button_size.y) / 2);
              if (ImGui::InvisibleButton("", button_size)) {
                entry->SetToggleOnRelease(!entry->IsToggleOnRelease());
              }
              ImVec2      button_pos  = ImGui::GetItemRectMin();
              std::string button_text = std::string(
                  entry->IsToggleOnRelease()
                      ? translator_->Get("menu.option.override.Hold")
                      : translator_->Get("menu.option.override.Toggle"));
              auto button_text_size = ImGui::CalcTextSize(button_text.c_str());
              utils::ToSingleLine(button_text);
              e_dl->AddRectFilled(button_pos, button_pos + button_size,
                                  opt.theme_->GetBgButton(), opt.Scale(4));
              e_dl->AddText(
                  button_pos + ImVec2(opt.Scale(6),
                                      (button_size.y - button_text_size.y) / 2),
                  opt.theme_->GetColorButtonText(), button_text.c_str());
            }
            ImGui::PopID();

            ImGui::SameLine(0, opt.Scale(8));

            // configurer
            ImGui::PushID(2);
            if (o_type == kTypeBool) {
              ImVec2 button_size = opt.Scale(14, 14);
              ImGui::SetCursorPosY((entry_size.y - button_size.y) / 2);
              ImGui::InvisibleButton("", button_size);
              RenderBoolConfigurer(
                  opt, e_dl,
                  reinterpret_cast<
                      ft_prop::Property<bool>::TypedOverrideData::Entry*>(
                      entry));
            } else {
              ImVec2 button_size = opt.Scale(16, 16);
              ImGui::SetCursorPosY((entry_size.y - button_size.y) / 2);
              if (ImGui::InvisibleButton("", button_size)) {
                // todo open popup
              }
              // todo draw icon
            }
            ImGui::PopID();

            // delete
            ImGui::PushID(3);
            {
              ImVec2 button_size = opt.Scale(16, 16);
              ImGui::SetCursorPosX(entry_size.x - button_size.x);
              ImGui::SetCursorPosY((entry_size.y - button_size.y) / 2);
              if (ImGui::InvisibleButton("", button_size)) {
                override_data->DeleteEntryAt(i);
              }
              utils::DbgRectLastItem(e_dl, opt.theme_->GetColorDeleteButton());
            }
            ImGui::PopID();

            ImGui::EndChild();
          }
        }
        popup ? ImGui::EndPopup() : ImGui::End();
        p_dl->ChannelsSetCurrent(0);
        // popup bg
        {
          auto p_min = p_data->Pos;
          auto p_max = p_min + p_data->Size;
          p_dl->AddRectFilled(p_min, p_max, opt.theme_->GetBgPopup(),
                              opt.Scale(6));
          p_dl->AddRect(p_min, p_max, opt.theme_->GetBorderPopup(),
                        opt.Scale(6), opt.scale_);
        }
        p_dl->ChannelsMerge();
        ImGui::PopStyleVar(2);
      }
      ImGui::PopID();
    }
    element_x -= opt.Scale(6);
    do {
      if (!option->IsAdvanced()) break;
      auto advanced_option =
          reinterpret_cast<configure::AdvancedOption*>(option);
      if (advanced_option->GetSubOptionsView().empty()) break;
      ImGui::PushID(3);
      ImVec2 sub_button_size = opt.Scale(16, 16);
      element_x -= sub_button_size.x;
      ImGui::SetCursorPos(
          ImVec2(element_x, (o_size.y - sub_button_size.y) / 2.0f));
      ImGui::PushID(0);
      if (ImGui::InvisibleButton("", sub_button_size)) {
        ImGui::OpenPopup(ImGui::GetID(1));
      }
      float alpha =
          iam_tween_float(ImGui::GetID(2), ImGui::GetID(1),
                          ImGui::IsPopupOpen(ImGui::GetID(1), 0) ? 1 : 0, 0.3f,
                          iam_ease_preset(iam_ease_out_cubic),
                          iam_policy_crossfade, ImGui::GetIO().DeltaTime);

      if (alpha > 0) {
        PushAlphaMul(alpha);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, opt.Scale(6, 2));
        bool popup  = ImGui::BeginPopupEx(ImGui::GetID(1),
                                          ImGuiWindowFlags_AlwaysAutoResize |
                                              ImGuiWindowFlags_NoTitleBar |
                                              ImGuiWindowFlags_NoSavedSettings |
                                              ImGuiWindowFlags_NoBackground,
                                          false);
        auto p_data = ImGui::GetCurrentWindowRead();
        auto p_dl   = ImGui::GetWindowDrawList();

        p_dl->ChannelsSplit(2);
        p_dl->ChannelsSetCurrent(1);
        // sub options
        ImVec2 sub_size = opt.Scale(200, 24);
        for (auto sub : advanced_option->GetSubOptionsView()) {
          ImGui::BeginChild(ImGui::GetID(sub), sub_size);
          RenderOption(opt, p_dl, sub, ImGui::GetWindowPos(), sub_size);
          ImGui::EndChild();
        }
        popup ? ImGui::EndPopup() : ImGui::End();
        p_dl->ChannelsSetCurrent(0);
        // popup bg
        {
          auto p_min = p_data->Pos;
          auto p_max = p_min + p_data->Size;
          p_dl->AddRectFilled(p_min, p_max, opt.theme_->GetBgPopup(),
                              opt.Scale(6));
          p_dl->AddRect(p_min, p_max, opt.theme_->GetBorderPopup(),
                        opt.Scale(6), opt.scale_);
        }
        p_dl->ChannelsMerge();
        ImGui::PopStyleVar(2);
      }

      ImGui::PopID();
      utils::DbgRectLastItem(o_dl, opt.theme_->GetColorConfigureButton());
      ImGui::PopID();
    } while (false);
    ImGui::PopID();
  } while (false);
}
}  // namespace ft::menu
