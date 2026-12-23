// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// type.hpp - Okay Engine

#pragma once

#include <string_view>
#include <tuple>
#include <variant>
#include <type_traits>

namespace okay {
struct NoneType {};

template <typename>
inline constexpr bool dependent_false_v = false;

template <std::size_t N>
struct FixedString {
    char value[N]{};

    constexpr FixedString(const char (&str)[N]) {
        for (std::size_t i = 0; i < N; ++i)
            value[i] = str[i];
    }

    constexpr std::string_view sv() const {
        return {value, N - 1};
    }  // drop '\0'
};

template <std::size_t N>
FixedString(const char (&)[N]) -> FixedString<N>;

template <class Tuple, class Fn, std::size_t... I>
static void tupleForEachImpl(Tuple&& t, Fn&& fn, std::index_sequence<I...>) {
    (fn(std::get<I>(t)), ...);
}

template <class Tuple, class Fn>
static void tupleForEach(Tuple&& t, Fn&& fn) {
    constexpr std::size_t N = std::tuple_size_v<std::remove_reference_t<Tuple>>;
    tupleForEachImpl(std::forward<Tuple>(t), std::forward<Fn>(fn), std::make_index_sequence<N>{});
}

template <typename T, typename Variant>
struct IsVariantMember : std::false_type {};

template <typename T, typename... Ts>
struct IsVariantMember<T, std::variant<Ts...>> :
    std::bool_constant<(std::same_as<T, Ts> || ...)> {};

template <typename T, typename Variant>
concept VariantMember = IsVariantMember<T, Variant>::value;

};  // namespace okay
