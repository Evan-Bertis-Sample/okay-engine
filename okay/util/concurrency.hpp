// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// concurrency.hpp - Okay Engine

#pragma once

namespace okay {

struct NullMutex {
    constexpr NullMutex() noexcept = default;
    ~NullMutex() noexcept = default;

    constexpr void lock() noexcept {};
    constexpr void try_lock() noexcept {};
    constexpr void unlock() noexcept {}
};

}  // namespace okay
