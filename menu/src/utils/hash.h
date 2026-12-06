//
// Created by addo6544 on 2026/10/9.
//

#ifndef FUTALITY_HASH_INL
#define FUTALITY_HASH_INL

#include <cstddef>
#include <functional>

namespace utils
{
    constexpr static std::size_t HashCombine(std::size_t seed, std::size_t value) noexcept
    {
        return seed ^ (value + 0x9e3779b9U + (seed << 6) + (seed >> 2));
    }

    struct StringHasher
    {
        using is_transparent = void;

        size_t operator()(std::string_view str) const noexcept
        {
            return std::hash<std::string_view>{}(str);
        }

        size_t operator()(const std::string& str) const noexcept
        {
            return std::hash<std::string_view>{}(str);
        }

        size_t operator()(const char* str) const noexcept
        {
            return std::hash<std::string_view>{}(str);
        }
    };

    struct StringComparer
    {
		using is_transparent = void;

        bool operator()(std::string_view l, std::string_view r) const noexcept
        {
            return l == r;
        }
    };
}

#endif //FUTALITY_HASH_INL
