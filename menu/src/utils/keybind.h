//
// Created by addo6544 on 2026/10/23.
//

#ifndef FUTALITY_KEYBIND_H
#define FUTALITY_KEYBIND_H

#include <algorithm>
#include <vector>

#include "imgui.h"

namespace ft_keybind {
class BindableManager;
class Bindable {
  BindableManager* manager_;
  int              priority_;

 protected:
  friend BindableManager;
  virtual void ToggleCallback(bool key_down) noexcept = 0;

 public:
  virtual int GetKeybind() const noexcept = 0;
  explicit Bindable(BindableManager* manager, int priority = 10) noexcept;
  virtual ~Bindable() noexcept;

  Bindable(const Bindable&)            = delete;
  Bindable& operator=(const Bindable&) = delete;

  Bindable(Bindable&&)            = delete;
  Bindable& operator=(Bindable&&) = delete;
};

class BindableManager {
  std::vector<Bindable*> bindables_;

 public:
  void Register(Bindable* bindable) noexcept {
    bindables_.push_back(bindable);
    std::ranges::sort(bindables_.begin(), bindables_.end(), [](auto a, auto b) {
      return a->priority_ > b->priority_;
    });
  }
  void Unregister(Bindable* bindable) noexcept {
    std::erase_if(bindables_, [bindable](auto e) { return e == bindable; });
  }

  void HandleInput() const noexcept {
    for (auto b : bindables_) {
      if (auto key = b->GetKeybind(); key != 0) {
        if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(key), false)) {
          b->ToggleCallback(true);
        } else if (ImGui::IsKeyReleased(static_cast<ImGuiKey>(key))) {
          b->ToggleCallback(false);
        }
      }
    }
  }
};

inline Bindable::Bindable(BindableManager* manager, int priority) noexcept
    : manager_(manager), priority_(priority) {
  manager->Register(this);
}

inline Bindable::~Bindable() noexcept { manager_->Unregister(this); }
}  // namespace ft_keybind

#endif  // FUTALITY_KEYBIND_H
