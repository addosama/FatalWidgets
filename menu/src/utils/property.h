//
// Created by addo6544 on 2026/10/16.
//

#ifndef FUTALITY_PROPERTY_H
#define FUTALITY_PROPERTY_H

#include <algorithm>
#include <cmath>
#include <functional>
#include <type_traits>
#include <vector>

#include "ankerl/unordered_dense.h"
#include "keybind.h"

namespace ft_prop {
struct IOverrideData {
  struct IEntry : ft_keybind::Bindable {
    virtual bool IsToggled() const noexcept              = 0;
    virtual bool IsToggleOnRelease() const noexcept      = 0;
    virtual void SetKeybind(int keybind) noexcept        = 0;
    virtual void SetToggleOnRelease(bool value) noexcept = 0;

    explicit IEntry(ft_keybind::BindableManager* bindable_manager) noexcept
        : Bindable(bindable_manager) {}
  };

  virtual void    CreateDefaultEntry() noexcept         = 0;
  virtual void    DeleteEntryAt(size_t idx) noexcept    = 0;
  virtual int     GetEntryCount() const noexcept        = 0;
  virtual IEntry* GetEntryAt(size_t idx) const noexcept = 0;

  virtual bool HasActivatedEntry() const noexcept = 0;

  virtual ~IOverrideData() noexcept = default;
};

struct IProperty {
  virtual ~IProperty() = default;
  virtual void EnableOverriding(
      ft_keybind::BindableManager* bindable_manager) noexcept = 0;
  virtual bool           IsOverridingEnabled() const noexcept = 0;
  virtual IOverrideData* GetIOverrideData() const noexcept    = 0;
};

template <typename T>
class Property : public IProperty {
 public:
  using Value = T;
  using ValueRef =
      std::conditional_t<std::is_scalar_v<Value>, Value, const Value&>;

  using CbValueChanged = std::function<void(ValueRef prev, ValueRef current)>;

  class TypedOverrideData : public IOverrideData {
    Property*                    parent_prop_;
    ft_keybind::BindableManager* bindable_manager_;

   public:
    class Entry : public IEntry {
      TypedOverrideData* parent_;
      Value              value_;
      int                keybind_;
      bool               hold_mode_;
      bool               toggled_;

     public:
      Entry(TypedOverrideData* parent, ValueRef default_value, int keybind = 0,
            bool hold_mode = false) noexcept
          : IEntry(parent->bindable_manager_),
            parent_(parent),
            value_(default_value),
            keybind_(keybind),
            toggled_(false),
            hold_mode_(hold_mode) {}
      [[nodiscard]]
      ValueRef GetValue() const noexcept {
        return value_;
      }
      void SetValue(Value value) noexcept {
        if (!parent_->GetParentProp()->ProcessValue(value)) return;
        if (value_ == value) return;
        if (parent_->HasCbValueChange() &&
            parent_->GetEffectiveEntry() == this) {
          Value prev = value_;
          value_     = value;
          parent_->UpdateEffectiveValue(prev, value_);
        } else {
          value_ = value;
        }
      }

      void SetToggled(bool toggled) noexcept {
        if (toggled == toggled_) return;
        toggled_ = toggled;
        parent_->UpdateEntryState(this);
      }

      [[nodiscard]]
      bool IsToggled() const noexcept override {
        return toggled_;
      }
      [[nodiscard]]
      bool IsToggleOnRelease() const noexcept override {
        return hold_mode_;
      }
      void SetToggleOnRelease(bool value) noexcept override {
        hold_mode_ = value;
      }
      void SetKeybind(int keybind) noexcept override { keybind_ = keybind; }

      [[nodiscard]]
      int GetKeybind() const noexcept override {
        return keybind_;
      }

      [[nodiscard]]
      TypedOverrideData* GetParent() const noexcept {
        return parent_;
      }

      ~Entry() override { SetToggled(false); }

      Entry(const Entry&)  = delete;
      Entry(const Entry&&) = delete;

      Entry& operator=(const Entry&) = delete;
      Entry& operator=(Entry&&)      = delete;

     protected:
      void ToggleCallback(bool key_down) noexcept override {
        if (key_down || hold_mode_) {
          SetToggled(!toggled_);
        }
      }
    };
    [[nodiscard]]
    Property* GetParentProp() const noexcept {
      return parent_prop_;
    }

   private:
    std::vector<Entry*>                 activated_entries;
    std::vector<std::unique_ptr<Entry>> registered_entries_;

    [[nodiscard]]
    bool HasCbValueChange() const noexcept {
      return parent_prop_->cb_value_changed_ != nullptr;
    }
    void UpdateEffectiveValue(ValueRef prev, ValueRef current) noexcept {
      parent_prop_->cb_value_changed_(prev, current);
    }
    void UpdateEntryState(Entry* entry) noexcept {
      if (entry->IsToggled()) {
        if (HasCbValueChange()) {
          ValueRef last_effective_value =
              GetEffectiveValue(parent_prop_->GetBaseValue());
          activated_entries.push_back(entry);
          ValueRef effective_value = GetEffectiveValue(last_effective_value);
          if (effective_value != last_effective_value) {
            UpdateEffectiveValue(last_effective_value, effective_value);
          }
        } else {
          activated_entries.push_back(entry);
        }
      } else {
        if (HasCbValueChange()) {
          ValueRef last_effective_value =
              GetEffectiveValue(parent_prop_->GetBaseValue());
          std::erase_if(activated_entries,
                        [entry](auto e) { return e == entry; });
          ValueRef effective_value =
              GetEffectiveValue(parent_prop_->GetBaseValue());
          if (effective_value != last_effective_value) {
            UpdateEffectiveValue(last_effective_value, effective_value);
          }
        } else {
          std::erase_if(activated_entries,
                        [entry](auto e) { return e == entry; });
        }
      }
    }

   public:
    [[nodiscard]]
    Entry* GetEffectiveEntry() const noexcept {
      if (activated_entries.empty()) return nullptr;
      return activated_entries.back();
    }
    [[nodiscard]]
    const Value* GetEffectiveValue() const noexcept {
      auto entry = GetEffectiveEntry();
      if (!entry) return nullptr;
      return entry->GetValue();
    }
    [[nodiscard]]
    ValueRef GetEffectiveValue(ValueRef fallback) const noexcept {
      auto entry = GetEffectiveEntry();
      if (!entry) return fallback;
      return entry->GetValue();
    }

    [[nodiscard]]
    bool HasRegisteredEntry() const noexcept {
      return !registered_entries_.empty();
    }
    [[nodiscard]]
    bool HasActivatedEntry() const noexcept override {
      return !activated_entries.empty();
    }

    void CreateDefaultEntry() noexcept override {
      registered_entries_.push_back(
          std::make_unique<Entry>(this, parent_prop_->GetBaseValue()));
    }
    void DeleteEntryAt(size_t idx) noexcept override {
      auto target = registered_entries_.at(idx).get();
      target->SetToggled(false);
      std::erase_if(activated_entries,
                    [target](auto e) { return e == target; });
      registered_entries_.erase(registered_entries_.begin() + idx);
    }
    [[nodiscard]]
    int GetEntryCount() const noexcept override {
      return registered_entries_.size();
    }
    [[nodiscard]]
    IEntry* GetEntryAt(size_t idx) const noexcept override {
      return registered_entries_.at(idx).get();
    }

    explicit TypedOverrideData(
        Property*                    parent_prop,
        ft_keybind::BindableManager* bindable_manager) noexcept
        : parent_prop_(parent_prop), bindable_manager_(bindable_manager) {}
  };

 protected:
  CbValueChanged cb_value_changed_;

  Value value_;

  std::unique_ptr<TypedOverrideData> override_data_ = nullptr;

 public:
  [[nodiscard]]
  ValueRef GetBaseValue() const noexcept {
    return value_;
  }
  virtual void SetBaseValue(ValueRef value) noexcept {
    if (value == value_) return;
    if (override_data_ && override_data_->HasActivatedEntry()) {
      value_ = value;
    } else {
      if (cb_value_changed_) {
        Value prev = value_;
        value_     = value;
        cb_value_changed_(prev, value_);
      } else {
        value_ = value;
      }
    }
  }

  [[nodiscard]]
  TypedOverrideData* GetTypedOverrideData() const noexcept {
    return override_data_.get();
  }

  void EnableOverriding(
      ft_keybind::BindableManager* bindable_manager) noexcept override {
    if (override_data_) return;
    override_data_ =
        std::make_unique<TypedOverrideData>(this, bindable_manager);
  }
  [[nodiscard]]
  bool IsOverridingEnabled() const noexcept override {
    return override_data_ != nullptr;
  }
  [[nodiscard]]
  IOverrideData* GetIOverrideData() const noexcept override {
    return override_data_.get();
  }
  [[nodiscard]]
  ValueRef GetEffectiveValue() const noexcept {
    if (override_data_) {
      return override_data_->GetEffectiveValue(value_);
    }
    return value_;
  }

  virtual bool ProcessValue(Value& value) const noexcept { return true; }

  operator ValueRef() const noexcept { return GetEffectiveValue(); }

  explicit Property(ValueRef         default_value,
                    CbValueChanged&& cb_value_changed) noexcept
      : cb_value_changed_(cb_value_changed), value_(default_value) {}
};

class BoolProperty : public Property<bool> {
 public:
  explicit BoolProperty(const bool       value,
                        CbValueChanged&& callback = {}) noexcept
      : Property(value, std::move(callback)) {}
};

struct ModeContainer {
  std::string_view key_;

  constexpr ModeContainer(std::string_view key) noexcept : key_(key) {}

  [[nodiscard]]
  std::string_view GetString() const noexcept {
    return key_;
  }

  operator std::string_view() const noexcept { return key_; }
};

using Mode = const ModeContainer*;

class ModeProperty : public Property<Mode> {
  const Mode* modes_begin_;
  int         modes_size_;

 public:
  template <typename T>
  explicit ModeProperty(Mode value, const T& values,
                        CbValueChanged&& callback = {}) noexcept
      : Property(value, std::move(callback)) {
    static_assert(std::is_standard_layout_v<T>);

    modes_begin_ = reinterpret_cast<const Mode*>(&values._modes_begin_) + 1;
    modes_size_  = sizeof(T) / sizeof(Mode) - 1;
  }

  [[nodiscard]]
  int GetModeCount() const noexcept {
    return modes_size_;
  }
  [[nodiscard]]
  const Mode* GetModesBegin() const noexcept {
    return modes_begin_;
  }

  bool ProcessValue(Value& value) const noexcept override {
    if (value < *modes_begin_ || value >= *modes_begin_ + modes_size_)
      return false;
    return true;
  }

  void SetBaseValue(Value value) noexcept override {
    if (!ProcessValue(value)) return;
    Property::SetBaseValue(value);
  }
};

template <typename T>
class INumberProperty : public Property<T> {
  using NValue    = Property<T>::Value;
  using NValueRef = Property<T>::ValueRef;

 protected:
  NValue step_;
  NValue min_value_;
  NValue max_value_;

 public:
  bool ProcessValue(NValue& value) const noexcept override {
    value =
        std::clamp(static_cast<NValue>(std::round(static_cast<float>(value) /
                                                  static_cast<float>(step_))) *
                       step_,
                   min_value_, max_value_);
    return true;
  }

  void SetBaseValue(NValue value) noexcept override {
    if (!ProcessValue(value)) return;
    Property<T>::SetBaseValue(value);
  }

  [[nodiscard]]
  NValueRef GetMinValue() const noexcept {
    return min_value_;
  }

  [[nodiscard]]
  NValueRef GetMaxValue() const noexcept {
    return max_value_;
  }

  [[nodiscard]]
  NValueRef GetStepValue() const noexcept {
    return step_;
  }

 protected:
  explicit INumberProperty(NValue value, NValue min, NValue max, NValue step,
                           Property<T>::CbValueChanged&& callback) noexcept
      : Property<T>(
            std::clamp(static_cast<NValue>(std::round(value / step)) * step,
                       min, max),
            std::move(callback)),
        step_(step),
        min_value_(static_cast<NValue>(std::round(min / step_)) * step_),
        max_value_(static_cast<NValue>(std::round(max / step_)) * step_) {}
};

class IntProperty : public INumberProperty<int> {
 public:
  explicit IntProperty(Value value, Value min, Value max, Value step,
                       CbValueChanged&& callback = {}) noexcept
      : INumberProperty(value, min, max, step, std::move(callback)) {}
};

class FloatProperty : public INumberProperty<float> {
 public:
  explicit FloatProperty(Value value, Value min, Value max, Value step,
                         CbValueChanged&& callback = {}) noexcept
      : INumberProperty(value, min, max, step, std::move(callback)) {}
};

using FlagContainer = ModeContainer;
using Flag          = const FlagContainer*;
using FlagSet       = ankerl::unordered_dense::set<Flag>;

inline bool operator&(const FlagSet& set, Flag flag) noexcept {
  return set.contains(flag);
}

class FlagProperty : public Property<FlagSet> {
  const Flag* flags_begin_;
  int         flags_size_;

 public:
  template <typename T>
  explicit FlagProperty(FlagSet&& value, const T& values,
                        CbValueChanged&& callback = {}) noexcept
      : Property(std::move(value), std::move(callback)) {
    static_assert(std::is_standard_layout_v<T>);

    flags_begin_ = reinterpret_cast<const Flag*>(&values._modes_begin_) + 1;
    flags_size_  = sizeof(T) / sizeof(Flag) - 1;
  }

  [[nodiscard]]
  int GetFlagCount() const noexcept {
    return flags_size_;
  }
  [[nodiscard]]
  const Flag* GetFlagsBegin() const noexcept {
    return flags_begin_;
  }

  [[nodiscard]]
  bool IsValueValid(ValueRef value_set) const noexcept {
    return std::ranges::all_of(value_set, [this](auto value) {
      return value >= *flags_begin_ && value < *flags_begin_ + flags_size_;
    });
  }

  bool ProcessValue(Value& value_set) const noexcept override {
    return IsValueValid(value_set);
  }

  void SetBaseValue(ValueRef value) noexcept override {
    if (!IsValueValid(value)) return;
    Property::SetBaseValue(value);
  }
};
}  // namespace ft_prop

#endif  // FUTALITY_PROPERTY_H
