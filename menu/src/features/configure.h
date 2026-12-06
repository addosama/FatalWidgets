//
// Created by addo6544 on 2026/10/16.
//

#ifndef FUTALITY_CONFIGURE_H
#define FUTALITY_CONFIGURE_H

#include <memory>
#include <vector>

#include "utils/i18n.h"
#include "utils/property.h"

namespace ft::configure {
namespace option_flags {
enum : unsigned {
  kConstantZero = 0,

  kOffsetFlag     = 0,
  kBitsFlag       = 2,
  kMaskFlag       = 0b11,
  kFlagNone       = 0,
  kFlagAdvanced   = 1,
  kFlagNumberType = 1 << 1,

  kOffsetType = kBitsFlag,
  kBitsType   = 4,
  kMaskType   = 0b1111 << kOffsetType,
  kTypeBool   = 1 << kOffsetType,
  kTypeMode   = 2 << kOffsetType,
  kTypeInt    = 3 << kOffsetType,
  kTypeFloat  = 4 << kOffsetType,
  kTypeFlag   = 5 << kOffsetType
};
}  // namespace option_flags

using OptionFlag = decltype(option_flags::kConstantZero);

constexpr OptionFlag& operator|=(OptionFlag&      lhs,
                                 const OptionFlag rhs) noexcept {
  return lhs = static_cast<OptionFlag>(lhs | rhs);
}
constexpr OptionFlag& operator&=(OptionFlag&      lhs,
                                 const OptionFlag rhs) noexcept {
  return lhs = static_cast<OptionFlag>(lhs & rhs);
}

class Option : public i18n::Component {
 protected:
  std::unique_ptr<ft_prop::IProperty> property_;
  OptionFlag                          flags_;

  Option(std::string_view key, std::unique_ptr<ft_prop::IProperty>&& property,
         unsigned flags, void** ptr_out)
      : Component(key), property_(std::move(property)) {
    flags_ = static_cast<OptionFlag>(flags);
    if (ptr_out) {
      *ptr_out = property_.get();
    }
  }

 public:
  Option(std::string_view                         key,
         std::unique_ptr<ft_prop::BoolProperty>&& property,
         decltype(property.get())*                ptr_out = nullptr) noexcept
      : Option(key, std::move(property), option_flags::kTypeBool,
               reinterpret_cast<void**>(ptr_out)) {}

  Option(std::string_view                         key,
         std::unique_ptr<ft_prop::ModeProperty>&& property,
         decltype(property.get())*                ptr_out = nullptr) noexcept
      : Option(key, std::move(property), option_flags::kTypeMode,
               reinterpret_cast<void**>(ptr_out)) {}

  Option(std::string_view key, std::unique_ptr<ft_prop::IntProperty>&& property,
         decltype(property.get())* ptr_out = nullptr) noexcept
      : Option(key, std::move(property),
               option_flags::kTypeInt | option_flags::kFlagNumberType,
               reinterpret_cast<void**>(ptr_out)) {}

  Option(std::string_view                          key,
         std::unique_ptr<ft_prop::FloatProperty>&& property,
         decltype(property.get())*                 ptr_out = nullptr) noexcept
      : Option(key, std::move(property),
               option_flags::kTypeFloat | option_flags::kFlagNumberType,
               reinterpret_cast<void**>(ptr_out)) {}

  Option(std::string_view                         key,
         std::unique_ptr<ft_prop::FlagProperty>&& property,
         decltype(property.get())*                ptr_out = nullptr) noexcept
      : Option(key, std::move(property), option_flags::kTypeFlag,
               reinterpret_cast<void**>(ptr_out)) {}

  OptionFlag          GetFlags() const noexcept { return flags_; }
  ft_prop::IProperty* GetProperty() const noexcept { return property_.get(); }

  bool IsAdvanced() const noexcept {
    return flags_ & OptionFlag::kFlagAdvanced;
  }
};

class AdvancedOption : public Option {
  std::vector<Option*> sub_options_;

 public:
  explicit AdvancedOption(Option&&               main,
                          std::vector<Option*>&& sub_options) noexcept
      : Option(std::move(main)), sub_options_(std::move(sub_options)) {
    flags_ |= OptionFlag::kFlagAdvanced;
  }

  explicit AdvancedOption(Option&& main) noexcept : Option(std::move(main)) {
    flags_ |= OptionFlag::kFlagAdvanced;
  }

  [[nodiscard]]
  const std::vector<Option*>& GetSubOptionsView() const noexcept {
    return sub_options_;
  }

  [[nodiscard]]
  std::vector<Option*>& GetSubOptions() noexcept {
    return sub_options_;
  }
};

class OptionGroup : public i18n::Component {
 public:
  enum class HeightPolicy {
    kAuto,
    kFull,
    kSuit,
    kFixed
  };

 private:
  std::vector<AdvancedOption*> options_;
  HeightPolicy                 height_policy_;
  float                        fixed_height_;

 public:
  explicit OptionGroup(std::string_view               key,
                       std::vector<AdvancedOption*>&& options,
                       HeightPolicy height_policy = HeightPolicy::kAuto,
                       float        fixed_height  = 0) noexcept
      : Component(key),
        options_(std::move(options)),
        height_policy_(height_policy),
        fixed_height_(fixed_height) {}

  std::vector<AdvancedOption*>& GetOptions() noexcept { return options_; }

  const std::vector<AdvancedOption*>& GetOptionsView() const noexcept {
    return options_;
  }

  HeightPolicy GetHeightPolicy() const noexcept { return height_policy_; }

  float GetFixedHeight() const noexcept { return fixed_height_; }
};

class OptionSubPage : public i18n::Component {
  std::vector<OptionGroup*> groups_;

 public:
  explicit OptionSubPage(std::string_view            key,
                         std::vector<OptionGroup*>&& groups) noexcept
      : Component(key), groups_(std::move(groups)) {}

  std::vector<OptionGroup*>& GetGroups() noexcept { return groups_; }

  const std::vector<OptionGroup*>& GetGroupsView() const noexcept {
    return groups_;
  }
};

class OptionPage : public i18n::Component {
  std::vector<OptionSubPage*> sub_pages_;

 public:
  explicit OptionPage(std::string_view              key,
                      std::vector<OptionSubPage*>&& sub_pages) noexcept
      : Component(key), sub_pages_(std::move(sub_pages)) {}

  std::vector<OptionSubPage*>& GetSubPages() noexcept { return sub_pages_; }

  const std::vector<OptionSubPage*>& GetSubPagesView() const noexcept {
    return sub_pages_;
  }
};

class OptionCategory : public i18n::Component {
  std::u8string_view       icon_;
  std::vector<OptionPage*> pages_;

 public:
  OptionCategory(std::u8string_view icon, std::string_view key,
                 std::vector<OptionPage*>&& page) noexcept
      : Component(key), icon_(icon), pages_(std::move(page)) {}

  std::u8string_view              GetIcon() const noexcept { return icon_; }
  const std::vector<OptionPage*>& GetPagesView() const noexcept {
    return pages_;
  }

  std::vector<OptionPage*>& GetPages() noexcept { return pages_; }
};

class OptionManager {
  std::vector<OptionCategory*> options_;

 public:
  std::vector<OptionCategory*>& GetOptions() noexcept { return options_; }
};
}  // namespace ft::configure

#endif  // FUTALITY_CONFIGURE_H
