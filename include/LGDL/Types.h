#pragma once

#include <string_view>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <cstring>

namespace LGDL
{
    using GLuint = unsigned int;
    
    struct Vec2
    {
        float x;
        float y;
    };

    struct Mat3
    {
        float m[3][3];
    };

    struct Color
    {
        float r;
        float g;
        float b;
        float a;
    };

    struct Transform
    {
        Vec2 position;
        Vec2 scale;
        float rotation;
    };

    // for const char* which will just be referred to as c

    // Compile-time FNV-1a hash
    inline constexpr std::uint32_t c_hash(std::string_view str) noexcept {
        uint32_t h = 2166136261u;
        for (char c : str) {
            h ^= static_cast<uint8_t>(c);
            h *= 16777619u;
        }
        return h;
    }

    inline namespace literals {
        constexpr std::uint32_t operator""_lgdl(const char* str, std::size_t len) noexcept {
            return c_hash({str, len});
        }
    }

    // 1. hash as struct
    struct CHash {
        std::size_t operator()(const char* s) const noexcept {
            return c_hash(s);
        }
    };

    // 2. Custom Equality (compares the string contents)
    struct CEqual {
        bool operator()(const char* lhs, const char* rhs) const noexcept {
            return std::strcmp(lhs, rhs) == 0;
        }
    };
}