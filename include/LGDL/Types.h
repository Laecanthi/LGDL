#pragma once

#include <string_view>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <cstring>
#include <cmath>
#include <type_traits>

namespace LGDL
{
    // not strong so that OpenGL can use it normally
    using GLuint = std::uint32_t;
    using GLint = std::int32_t;

    // Strong types:

    template <typename T, typename Tag> // phantom tag ensures different tags can't implicitly convert between each other
    struct StrongType {
        T value{};

        StrongType() = default;

        // Explicit construction from type T
        explicit constexpr StrongType(T v) : value(v) {}

        // Implicit conversion back to type T
        constexpr operator T() const noexcept { return value; }

        // poisons all other tags
        template <typename U, typename OtherTag>
        requires (!std::is_same_v<Tag, OtherTag>)
        StrongType(StrongType<U, OtherTag>) = delete;

        // allow operators of same tag
        friend constexpr auto operator<=>(StrongType<T, Tag>, StrongType<T, Tag>) = default;

        [[nodiscard]] friend constexpr StrongType<T, Tag> operator+(StrongType<T, Tag> a, StrongType<T, Tag> b) noexcept {return StrongType<T, Tag>{a.value + b.value};};
        [[nodiscard]] friend constexpr StrongType<T, Tag> operator-(StrongType<T, Tag> a, StrongType<T, Tag> b) noexcept {return StrongType<T, Tag>{a.value - b.value};};

        [[nodiscard]] friend constexpr StrongType<T, Tag>& operator++(StrongType<T, Tag>& x) noexcept {++x.value;return StrongType<T, Tag>{x.value};};
        [[nodiscard]] friend constexpr StrongType<T, Tag>& operator--(StrongType<T, Tag>& x) noexcept {--x.value;return StrongType<T, Tag>{x.value};};

    };

    using ID = StrongType<int, struct GenericIDTag>;

    // different IDs for OpenGL that must not be confused with each other or the generic ID type but must be read by OpenGL
    
    using ShaderProgramID = StrongType<GLuint, struct ShaderProgramIDTag>; // 0 = bad
    using UniformID = StrongType<GLint, struct UniformIDTag>; // -1 = bad
    using FrameBufferID = StrongType<GLuint, struct FrameBufferIDTag>; // 0 = default
    using TextureID = StrongType<GLuint, struct TextureIDTag>; // 0 = null texture

    
    struct Vec2
    {
        float x = 0.0f;
        float y = 0.0f;

        constexpr Vec2& operator+=(Vec2 v) noexcept {
            x += v.x;
            y += v.y;
            
            return *this;
        }

        constexpr Vec2& operator-=(Vec2 v) noexcept {
            x -= v.x;
            y -= v.y;

            return *this;
        }

        constexpr Vec2& operator*=(float s) noexcept {
            x *= s;
            y *= s;

            return *this;
        }

        constexpr Vec2& operator/=(float s) noexcept {
            x /= s;
            y /= s;

            return *this;
        }

        [[nodiscard]] friend constexpr Vec2 operator+(Vec2 a, Vec2 b) noexcept {
            a += b;
            return a;
        }

        [[nodiscard]] friend constexpr Vec2 operator-(Vec2 a, Vec2 b) noexcept {
            a -= b;
            return a;
        }

        [[nodiscard]] friend constexpr Vec2 operator*(Vec2 v, float s) noexcept {
            v *= s;
            return v;
        }

        [[nodiscard]] friend constexpr Vec2 operator*(float s, Vec2 v) noexcept {
            v *= s;
            return v;
        }

        [[nodiscard]] friend constexpr Vec2 operator/(Vec2 v, float s) noexcept {
            v /= s;
            return v;
        }

        [[nodiscard]] friend constexpr Vec2 operator*(Vec2 a, Vec2 b) noexcept {
            return {a.x * b.x, a.y * b.y};
        }

        [[nodiscard]] friend constexpr Vec2 operator-(Vec2 v) noexcept {
            return {-v.x, -v.y};
        }

        bool operator==(const Vec2&) const = default;

        // functions

        float Mag()
        {
            return hypot(x, y);
        }

        float Dir()
        {
            return atan2(y, x);
        }

        /*Vec2 Polar(float angle, float mag)
        {
            return {cosf(angle) * mag, sinf(angle) * mag};
        }*/

        [[nodiscard]] friend constexpr float DistanceSquared(Vec2 a, Vec2 b) noexcept {
            float dx = a.x - b.x;
            float dy = a.y - b.y;
            return dx * dx + dy * dy;
        }
    };

    struct Mat3
    {
        float m[3][3];
    };

    struct Color // Color{} should be = Color{0,0,0,0}
    {
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        float a = 0.0f;
    };

    static_assert(std::is_standard_layout_v<Color>);
    static_assert(sizeof(Color) == 4 * sizeof(float)); // must be 4 floats
    static_assert(std::is_trivially_copyable_v<Color>);

    struct Transform
    {
        Vec2 position = {0.0f,0.0f};
        Vec2 scale = {1.0f,1.0f};
        float rotation = 0.0f;
    };

    static_assert(std::is_standard_layout_v<Transform>);
    static_assert(sizeof(Transform) == 5 * sizeof(float)); // must be 5 floats
    static_assert(std::is_trivially_copyable_v<Transform>);

    // for const char* which will just be referred to as c

    // FNV-1a hash (usable at compile time)
    constexpr std::uint32_t c_hash(std::string_view str) noexcept {
        constexpr std::uint32_t offset = 0x811C9DC5u;
        constexpr std::uint32_t prime = 0x01000193u;

        std::uint32_t h = offset;
        for (char c : str) {
            h ^= static_cast<std::uint8_t>(c);
            h *= prime;
        }
        return h;
    }

    inline namespace literals {
        consteval std::uint32_t operator""_lgdl(const char* str, std::size_t len) noexcept {
            return c_hash({str, len});
        }
    }
}