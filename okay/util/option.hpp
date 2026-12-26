// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// option.hpp - Okay Engine

#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace okay {

template <typename T>
struct is_reference_wrapper : std::false_type {};

template <typename U>
struct is_reference_wrapper<std::reference_wrapper<U>> : std::true_type {};

template <typename T>
struct unwrap_reference_wrapper {
    using type = T;
};

template <typename U>
struct unwrap_reference_wrapper<std::reference_wrapper<U>> {
    using type = U;
};

template <typename T>
using option_value_return_t = typename unwrap_reference_wrapper<T>::type&;

template <typename T>
using option_const_value_return_t = const typename unwrap_reference_wrapper<T>::type&;

template <typename T>
using option_rvalue_return_t = std::conditional_t<is_reference_wrapper<T>::value,
    typename unwrap_reference_wrapper<T>::type&,
    T>;

template <typename T>
class Option {
   public:
    static Option<T> some(T value) {
        return Option<T>(std::move(value));
    }

    static Option<T> none() {
        return Option<T>();
    }

    Option() = default;

    Option(const Option&) = default;
    Option(Option&&) = default;

    Option& operator=(const Option&) = default;
    Option& operator=(Option&&) = default;

    Option(T&& value) : _value(std::move(value)) {}
    Option(const T& value) : _value(value) {}

    Option& operator=(T&& value) {
        _value = std::move(value);
        return *this;
    }

    Option& operator=(const T& value) {
        _value = value;
        return *this;
    }

    template <typename... Args>
    T& emplace(Args&&... args) {
        return _value.emplace(std::forward<Args>(args)...);
    }

    void reset() noexcept {
        _value.reset();
    }

    option_value_return_t<T> operator*() & {
        return value();
    }

    option_const_value_return_t<T> operator*() const& {
        return value();
    }

    option_rvalue_return_t<T> operator*() && {
        return std::move(*this).value();
    }

    void operator*() const&& = delete;

    auto* operator->() & {
        return std::addressof(value());
    }

    const auto* operator->() const& {
        return std::addressof(value());
    }

    void operator->() && = delete;
    void operator->() const&& = delete;

    explicit operator bool() const noexcept {
        return isSome();
    }

    bool isSome() const noexcept {
        return _value.has_value();
    }

    bool isNone() const noexcept {
        return !_value.has_value();
    }

    option_value_return_t<T> value() & {
        checkValue();

        if constexpr (is_reference_wrapper<T>::value) {
            return _value->get();
        } else {
            return *_value;
        }
    }

    option_const_value_return_t<T> value() const& {
        checkValue();

        if constexpr (is_reference_wrapper<T>::value) {
            return _value->get();
        } else {
            return *_value;
        }
    }

    option_rvalue_return_t<T> value() && {
        checkValue();

        if constexpr (is_reference_wrapper<T>::value) {
            return _value->get();
        } else {
            return std::move(*_value);
        }
    }

    void value() const&& = delete;

   private:
    void checkValue() const {
        if (isNone()) {
            throw std::runtime_error("Tried to access value of none Option");
        }
    }

    std::optional<T> _value;
};

}  // namespace okay
