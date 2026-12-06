//
// Created by addo6544 on 2026/12/6.
//

#ifndef FUTALITY_MENU_SRC_ANKERL_UNORDERED_DENSE_H
#define FUTALITY_MENU_SRC_ANKERL_UNORDERED_DENSE_H
#include <unordered_map>
#include <unordered_set>

namespace ankerl::unordered_dense {

template <typename K, typename V, typename H = std::hash<V>,
          typename P = std::equal_to<V>>
using map = std::unordered_map<K, V, H, P>;

template <typename V, typename H = std::hash<V>, typename P = std::equal_to<V>>
using set = std::unordered_set<V, H, P>;

}  // namespace ankerl::unordered_dense

#endif  // FUTALITY_MENU_SRC_ANKERL_UNORDERED_DENSE_H
