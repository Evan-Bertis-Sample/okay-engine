// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vma.hpp - Okay Engine

#pragma once

#define VMA_DEBUG_LOG_FORMAT(format, ...)          \
    do {                                           \
        printf("[VMA] " format "\n", __VA_ARGS__); \
    } while (0)

#include <vma/vk_mem_alloc.h>
