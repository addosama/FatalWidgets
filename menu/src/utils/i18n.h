//
// Created by addo6544 on 2026/10/16.
//

#ifndef FUTALITY_I18N_INL
#define FUTALITY_I18N_INL

#include <string_view>

#include "ankerl/unordered_dense.h"
#include "hash.h"

namespace i18n {
struct Component {
  std::string_view i18n_key_;

  constexpr Component(std::string_view key) : i18n_key_(key) {}
};

class Translator {
  ankerl::unordered_dense::map<std::string_view, std::string,
                               utils::StringHasher, utils::StringComparer>
       map_;
  bool smart_translate = true;

 public:
  [[nodiscard]]
  std::string_view Get(std::string_view key) const noexcept {
    if (const auto it = map_.find(key); it != map_.end()) return it->second;
    if (smart_translate) {
      for (size_t result_begin = key.size() - 2; result_begin > 0;
           --result_begin) {
        if (key[result_begin] == '.') {
          return key.substr(result_begin + 1);
        }
      }
    }
    return key;
  }

  [[nodiscard]]
  std::string_view Get(const Component& component) const noexcept {
    return Get(component.i18n_key_);
  }

  [[nodiscard]]
  std::string_view Get(const Component* component) const noexcept {
    return Get(component->i18n_key_);
  }
};
}  // namespace i18n

#endif  // FUTALITY_I18N_INL
